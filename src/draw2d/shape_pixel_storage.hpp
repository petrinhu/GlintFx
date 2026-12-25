// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include "draw2d/ellipse_pixels.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/stroke_line_pixels.hpp"
#include "draw2d/stroke_rect_pixels.hpp"
#include "draw2d/triangle_batch.hpp"
#include "draw2d/triangle_pixel_vertices.hpp"

// draw2d/shape_pixel_storage.hpp - the subject: the fixed areas, reused by every call, where the
// shapes build their triangles in pixels before the piece list copies them (a triangle call, a
// line, a rectangle outline, an ellipse). The areas hold no state of the frame: the frame machine
// asks for one, builds into it, and keeps what it built. The ellipse area is about 240 KB and lives
// inside the frame machine, which create() puts on the heap, as ellipse_pixels.hpp asks.
//
// Nothing here includes a header of the operating system or of a GL implementation (GODS_LAWS.md
// GL-19).
namespace glintfx::draw2d {

// The pixel triangles of one shape call, read only while the piece list copies them.
struct shape_triangles {
    std::span<const colored_pixel_vertex> vertices;
    std::span<const std::uint32_t> indices;
};

class shape_pixel_storage {
  public:
    // `curve_max_error` is the largest distance of a drawn curve from the true one on the screen
    // (S5-C1, D-W8-566): the ellipses and the rounded caps of the lines read it here.
    shape_pixel_storage(batch_allocator allocator, double curve_max_error) noexcept
        : triangle_pixels(allocator), curve_distance(curve_max_error) {}
    shape_pixel_storage(const shape_pixel_storage &) = delete;
    shape_pixel_storage &operator=(const shape_pixel_storage &) = delete;
    ~shape_pixel_storage() = default;

    [[nodiscard]] triangle_pixel_vertices &triangle_call_area() noexcept { return triangle_pixels; }
    [[nodiscard]] stroke_line_pixels &line_area() noexcept { return stroke_pixels; }
    [[nodiscard]] stroke_rect_pixels &outline_area() noexcept { return rect_pixels; }
    [[nodiscard]] ellipse_pixels &ellipse_area() noexcept { return ellipse_triangles; }
    [[nodiscard]] double curve_max_error_pixels() const noexcept { return curve_distance; }

  private:
    triangle_pixel_vertices triangle_pixels;
    stroke_line_pixels stroke_pixels;
    stroke_rect_pixels rect_pixels;
    ellipse_pixels ellipse_triangles;
    double curve_distance;
};

} // namespace glintfx::draw2d
