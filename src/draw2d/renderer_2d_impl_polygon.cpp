// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// renderer_2d_impl::fill_polygon (R2D-FILL-POLYGON, P8): the one call of a filled polygon. The call
// is checked in the order of D-WP1-0214; its points are moved to pixel positions by the batch
// transform and rounded to single precision; the P7 pipeline gives the triangles, which go to the
// piece list as they are. They are already in pixels, so the transform is not applied twice.
#include "draw2d/renderer_2d_impl.hpp"

#include <cstdint>
#include <span>

#include <glintfx/core/polygon.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_call_check.hpp"
#include "draw2d/polygon_triangulation.hpp"
#include "draw2d/quad_vertices.hpp"
#include "draw2d/triangle_batch.hpp"

namespace glintfx {
namespace {

using glintfx::gltfx_vec2_world;

// The points of the call in pixel positions, rounded once to single precision. Rule 5 is checked on
// the wide values before any point is stored, so a point the vertex program would overflow is
// refused with nothing built.
enum class pixel_outcome : std::uint8_t { converted, out_of_range, out_of_memory };

pixel_outcome pixel_points(std::span<const gltfx_vec2_world> points,
                           const draw2d::pixel_affine &affine,
                           const draw2d::batch_allocator &allocator,
                           draw2d::pod_buffer<gltfx_vec2_world> &out) noexcept {
    for (const gltfx_vec2_world &world : points) {
        if (!draw2d::pixel_position_in_range(draw2d::pixel_position_of(world, affine))) {
            return pixel_outcome::out_of_range;
        }
    }
    if (!draw2d::ensure_room(allocator, out, points.size())) {
        return pixel_outcome::out_of_memory;
    }
    if (out.data == nullptr) {
        return pixel_outcome::out_of_memory; // ensure_room gave no block for a non-empty call
    }
    for (const gltfx_vec2_world &world : points) {
        const gltfx_vec2_screen narrowed =
            draw2d::narrowed_to_pixel(draw2d::pixel_position_of(world, affine));
        out.data[out.size++] =
            gltfx_vec2_world{static_cast<double>(narrowed.x), static_cast<double>(narrowed.y)};
    }
    return pixel_outcome::converted;
}

// The reason a triangulation status refuses the call: too many crossings, or a fault of the
// pipeline, which the card never sees as triangles.
gltfx_draw_2d_refusal refusal_of(draw2d::triangulation_status status) noexcept {
    return status == draw2d::triangulation_status::too_many_crossings ||
                   status == draw2d::triangulation_status::fault
               ? gltfx_draw_2d_refusal::too_many_crossings
               : gltfx_draw_2d_refusal::none;
}

} // namespace

void renderer_2d_impl::fill_polygon(gltfx_polygon_world polygon, gltfx_fill_rule rule,
                                    gltfx_rgba color, gltfx_draw_layer layer) noexcept {
    if (draw2d::is_empty_polygon_call(polygon.points.size())) {
        return; // nothing to draw, and not a piece (D-WP1-0218)
    }
    if (!frame_open) {
        tally.piece_outside_frame();
        return;
    }
    const gltfx_draw_2d_refusal refusal =
        draw2d::refusal_of_polygon_call(polygon.points.size(), polygon.contour_ends, polygon.points,
                                        color, static_cast<std::uint8_t>(rule));
    if (refusal != gltfx_draw_2d_refusal::none) {
        tally.piece_refused(refusal); // the whole call, once
        return;
    }
    draw2d::pod_buffer<gltfx_vec2_world> polygon_pixels;
    const pixel_outcome outcome = pixel_points(polygon.points, affine, allocator, polygon_pixels);
    if (outcome == pixel_outcome::out_of_range) {
        allocator.release(polygon_pixels.data);
        tally.piece_refused(gltfx_draw_2d_refusal::pixel_position_out_of_range);
        return;
    }
    if (outcome == pixel_outcome::out_of_memory) {
        allocator.release(polygon_pixels.data);
        tally.piece_dropped_out_of_memory();
        return;
    }
    draw2d::pod_buffer<gltfx_vec2_world> polygon_triangles;
    draw2d::triangulation_report report{};
    const draw2d::triangulation_status status = draw2d::triangulate_polygon(
        allocator,
        draw2d::triangulation_input{
            std::span<const gltfx_vec2_world>{polygon_pixels.data, polygon_pixels.size},
            polygon.contour_ends, rule},
        polygon_triangles, report);
    allocator.release(polygon_pixels.data);
    if (status != draw2d::triangulation_status::ok) {
        draw2d::release_triangle_points(allocator, polygon_triangles);
        if (status == draw2d::triangulation_status::out_of_memory) {
            tally.piece_dropped_out_of_memory();
        } else {
            tally.piece_refused(refusal_of(status));
        }
        return;
    }
    keep_polygon_triangles(polygon_triangles, color, layer);
    draw2d::release_triangle_points(allocator, polygon_triangles);
}

void renderer_2d_impl::keep_polygon_triangles(
    const draw2d::pod_buffer<gltfx_vec2_world> &polygon_triangles, gltfx_rgba color,
    gltfx_draw_layer layer) noexcept {
    draw2d::pod_buffer<draw2d::colored_pixel_vertex> polygon_vertices;
    draw2d::pod_buffer<std::uint32_t> polygon_indices;
    const bool room = draw2d::ensure_room(allocator, polygon_vertices, polygon_triangles.size) &&
                      draw2d::ensure_room(allocator, polygon_indices, polygon_triangles.size);
    if (!room) {
        allocator.release(polygon_vertices.data);
        allocator.release(polygon_indices.data);
        tally.piece_dropped_out_of_memory();
        return;
    }
    for (std::size_t i = 0; i < polygon_triangles.size; ++i) {
        const gltfx_vec2_world &p = polygon_triangles.data[i];
        polygon_vertices.data[polygon_vertices.size++] = draw2d::colored_pixel_vertex{
            gltfx_vec2_screen{static_cast<float>(p.x), static_cast<float>(p.y)}, color};
        polygon_indices.data[polygon_indices.size++] = static_cast<std::uint32_t>(i);
    }
    const bool added = pieces.add_triangles(
        std::span<const draw2d::colored_pixel_vertex>{polygon_vertices.data, polygon_vertices.size},
        std::span<const std::uint32_t>{polygon_indices.data, polygon_indices.size}, layer.value);
    allocator.release(polygon_vertices.data);
    allocator.release(polygon_indices.data);
    if (!added) {
        tally.piece_dropped_out_of_memory();
    }
}

} // namespace glintfx
