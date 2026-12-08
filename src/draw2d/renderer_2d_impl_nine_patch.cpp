// SPDX-License-Identifier: AGPL-3.0-or-later
// renderer_2d_impl_nine_patch.cpp - the frame path of renderer_2d_impl (R2D-NINEPATCH, N5b-1):
// the checks of the call (N4), the cut of the frame into parts and tiles (N2, N3), the limits of
// each tile (order section 2.1, leitura A), the mirror of the finished frame, and the transform of
// the batch, then one piece in the list (N5a).

#include "draw2d/renderer_2d_impl.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "draw2d/nine_patch_check.hpp"
#include "draw2d/nine_patch_geometry.hpp"
#include "draw2d/nine_patch_tiles.hpp"
#include "draw2d/piece_list.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/quad_vertices.hpp"
#include "draw2d/texture_extent.hpp"
#include "draw2d/texture_reader_check.hpp"
#include "draw2d/triangle_batch.hpp"

namespace glintfx::draw2d {
namespace {

// The part indices of nine_patch_part (nine_patch_geometry.hpp).
constexpr std::size_t kTop = 1;
constexpr std::size_t kLeft = 3;
constexpr std::size_t kMiddle = 4;
constexpr std::size_t kRight = 5;
constexpr std::size_t kBottom = 7;

// The axis of one part, as nine_patch_tiles.cpp builds it (the same fields, the same modes).
nine_patch_axis axis_of(double dest_min, double dest_max, double src_min, double src_max,
                        double tile_length, gltfx_nine_patch_repeat mode) noexcept {
    nine_patch_axis axis;
    axis.dest_min = dest_min;
    axis.dest_max = dest_max;
    axis.src_min = src_min;
    axis.src_max = src_max;
    axis.tile_length = tile_length;
    axis.mode = mode;
    return axis;
}

// The limits of one axis of one tile (section 2.1): a tiled axis reads the PART, half a texel in
// from each end of it, or the middle of it when it is shorter than a texel; a stretched axis (and
// a corner, or a thickness of a border) reads the image as one, 0 to 1.
void limits_of_axis(bool tiled, double part_min, double part_max, double extent, float &lo,
                    float &hi) noexcept {
    if (!tiled) {
        lo = 0.0F;
        hi = 1.0F;
        return;
    }
    if (part_max - part_min < 1.0) {
        lo = static_cast<float>(((part_min + part_max) / 2.0) / extent);
        hi = lo;
        return;
    }
    lo = static_cast<float>((part_min + 0.5) / extent);
    hi = static_cast<float>((part_max - 0.5) / extent);
}

// The four corners of a rectangle, in the order of quad_corners_world: TL, TR, BR, BL.
quad_corners_world corners_of(const gltfx_rect_world &rect) noexcept {
    const double x0 = rect.corner.x;
    const double y0 = rect.corner.y;
    const double x1 = rect.corner.x + rect.size.x;
    const double y1 = rect.corner.y + rect.size.y;
    return {gltfx_vec2_world{x0, y0}, gltfx_vec2_world{x1, y0}, gltfx_vec2_world{x1, y1},
            gltfx_vec2_world{x0, y1}};
}

} // namespace
} // namespace glintfx::draw2d

namespace glintfx {

void renderer_2d_impl::draw_nine_patch(const texture_2d_impl *texture,
                                       const gltfx_nine_patch_paint &paint,
                                       const gltfx_rect_world &rect,
                                       gltfx_draw_layer layer) noexcept {
    if (!frame_open) {
        tally.piece_outside_frame();
        return;
    }
    // A null texture has no extent to read: the owner refusal (texture_not_open) decides first.
    const draw2d::texture_extent extent =
        texture == nullptr ? draw2d::texture_extent{}
                           : draw2d::texture_extent{texture->width, texture->height};
    const draw2d::nine_patch_call call{paint, rect, draw2d::refusal_of_texture_owner(texture, this),
                                       extent};
    const gltfx_draw_2d_refusal refusal = draw2d::refusal_of_nine_patch_call(call);
    if (refusal != gltfx_draw_2d_refusal::none) {
        tally.piece_refused(refusal);
        return;
    }
    const draw2d::quad_corners_world rect_world = draw2d::corners_of(rect);
    if (!draw2d::quad_in_pixel_range(rect_world, affine)) {
        tally.piece_refused(gltfx_draw_2d_refusal::pixel_position_out_of_range);
        return;
    }
    const std::array<draw2d::nine_patch_piece, 9> parts =
        draw2d::split_nine_patch(paint.region.source, paint.patch, rect);
    const std::uint64_t tiles = draw2d::nine_patch_frame_tile_count(parts, paint.patch);
    // A frame with no tile is one piece drawn with nothing sent (P-16, the defaults): counted as
    // drawn, and it adds no vertex and no draw call.
    if (tiles == 0) {
        tally.piece_drawn();
        return;
    }
    // The owner check above already refused a null texture; this line states it for the reader
    // and for the analyzer, which reads the extent below.
    if (texture == nullptr) {
        tally.piece_refused(gltfx_draw_2d_refusal::texture_not_open);
        return;
    }
    const auto texture_width = static_cast<double>(texture->width);
    const auto texture_height = static_cast<double>(texture->height);
    const std::array<draw2d::nine_patch_part_tiles, 9> lengths =
        draw2d::nine_patch_tile_lengths(parts);
    draw2d::pod_buffer<draw2d::frame_quad> scratch{};
    if (!draw2d::ensure_room(scratch_allocator, scratch, static_cast<std::size_t>(tiles)) ||
        scratch.data == nullptr) {
        tally.piece_dropped_out_of_memory();
        return;
    }
    std::size_t written = 0;
    const bool mirror_x =
        (static_cast<std::uint8_t>(paint.region.mirror) & 1U) != 0U; // flip_left_right
    const bool mirror_y =
        (static_cast<std::uint8_t>(paint.region.mirror) & 2U) != 0U; // flip_top_bottom
    const double center_x = rect.corner.x + rect.size.x / 2.0;
    const double center_y = rect.corner.y + rect.size.y / 2.0;
    for (std::size_t index = 0; index < parts.size(); ++index) {
        const draw2d::nine_patch_piece &piece = parts[index];
        if (!piece.draws) {
            continue;
        }
        const bool repeats_x =
            index == draw2d::kTop || index == draw2d::kBottom || index == draw2d::kMiddle;
        const bool repeats_y =
            index == draw2d::kLeft || index == draw2d::kRight || index == draw2d::kMiddle;
        const draw2d::nine_patch_axis x =
            draw2d::axis_of(piece.dest_x_min, piece.dest_x_max, piece.src_u_min, piece.src_u_max,
                            lengths[index].x, paint.patch.repeat_horizontal);
        const draw2d::nine_patch_axis y =
            draw2d::axis_of(piece.dest_y_min, piece.dest_y_max, piece.src_v_min, piece.src_v_max,
                            lengths[index].y, paint.patch.repeat_vertical);
        const bool tiled_x =
            repeats_x && paint.patch.repeat_horizontal != gltfx_nine_patch_repeat::stretch;
        const bool tiled_y =
            repeats_y && paint.patch.repeat_vertical != gltfx_nine_patch_repeat::stretch;
        float u_lo = 0.0F;
        float u_hi = 1.0F;
        float v_lo = 0.0F;
        float v_hi = 1.0F;
        draw2d::limits_of_axis(tiled_x, piece.src_u_min, piece.src_u_max, texture_width, u_lo,
                               u_hi);
        draw2d::limits_of_axis(tiled_y, piece.src_v_min, piece.src_v_max, texture_height, v_lo,
                               v_hi);
        const std::uint64_t across = repeats_x ? draw2d::nine_patch_axis_tile_count(x) : 1;
        const std::uint64_t along = repeats_y ? draw2d::nine_patch_axis_tile_count(y) : 1;
        for (std::uint64_t ix = 0; ix < across; ++ix) {
            const draw2d::nine_patch_tile tx =
                repeats_x ? draw2d::nine_patch_axis_tile(x, ix)
                          : draw2d::nine_patch_tile{piece.dest_x_min, piece.dest_x_max,
                                                    piece.src_u_min, piece.src_u_max};
            for (std::uint64_t iy = 0; iy < along; ++iy) {
                const draw2d::nine_patch_tile ty =
                    repeats_y ? draw2d::nine_patch_axis_tile(y, iy)
                              : draw2d::nine_patch_tile{piece.dest_y_min, piece.dest_y_max,
                                                        piece.src_v_min, piece.src_v_max};
                // The mirror reflects the finished frame in the rectangle; the texture coordinates
                // stay with the corner they were given.
                const auto fx = [&](double value) {
                    return mirror_x ? 2.0 * center_x - value : value;
                };
                const auto fy = [&](double value) {
                    return mirror_y ? 2.0 * center_y - value : value;
                };
                const draw2d::quad_corners_world world{
                    gltfx_vec2_world{fx(tx.dest_min), fy(ty.dest_min)},
                    gltfx_vec2_world{fx(tx.dest_max), fy(ty.dest_min)},
                    gltfx_vec2_world{fx(tx.dest_max), fy(ty.dest_max)},
                    gltfx_vec2_world{fx(tx.dest_min), fy(ty.dest_max)}};
                const float u0 = static_cast<float>(tx.src_min / texture_width);
                const float u1 = static_cast<float>(tx.src_max / texture_width);
                const float v0 = static_cast<float>(ty.src_min / texture_height);
                const float v1 = static_cast<float>(ty.src_max / texture_height);
                draw2d::frame_quad &quad = scratch.data[written];
                quad.corners = draw2d::quad_vertices(world, affine);
                quad.texture_corners = {draw2d::quad_texture_corner{u0, v0, 1.0F},
                                        draw2d::quad_texture_corner{u1, v0, 1.0F},
                                        draw2d::quad_texture_corner{u1, v1, 1.0F},
                                        draw2d::quad_texture_corner{u0, v1, 1.0F}};
                quad.color = paint.tint;
                quad.limits = draw2d::frame_limits{u_lo, v_lo, u_hi, v_hi};
                ++written;
            }
        }
    }
    const bool added = pieces.add_frame(
        draw2d::frame_piece_input{std::span<const draw2d::frame_quad>{scratch.data, written},
                                  texture->gl_name,
                                  texture->filter == gltfx_texture_filter::pixel_art},
        layer.value);
    if (!added) {
        tally.piece_dropped_out_of_memory();
    }
    scratch_allocator.release(scratch.data);
}

} // namespace glintfx
