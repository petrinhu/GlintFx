// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rect.hpp>

// draw2d/clip_rect.hpp - R2D-CLIP-RECT, slice C1: the pure atoms of a rectangular clip in
// pixels. No GL, no memory, no exception: every function is noexcept and deterministic.
// Internal, not frozen ABI (the public API arrives in C3).
//
// THE RULES (the public text of C3 will promise them):
//   - Coordinates are physical pixels of the surface, origin at the top left, y down.
//   - A pixel is inside a clip when its CENTRE is inside it. For an axis, the first pixel is
//     ceil(edge - 0.5) and the end is ceil(far_edge - 0.5), exclusive. Two clips sharing an
//     edge written with the same coordinate cover each pixel along it exactly once.
//   - The rounding is done in double precision, on the finite input, and clamped to the surface
//     BEFORE it becomes an integer: a huge or negative double never reaches an int cast.
//   - The far edge is corner + size computed in double, so a float sum that overflows to
//     infinity in float (3e38 + 3e38) stays finite here.
//   - EMPTY is one canonical box, {0,0,0,0}: zero width or height, or no overlap with the
//     surface. An empty clip draws nothing (fail closed). It is a clip, NOT the absence of one.
//   - REFUSAL (invalid input) also yields the empty clip, and names its reason. The checks run
//     in this order, first hit wins: any NaN -> not_a_number; else any infinity -> infinite;
//     else a negative width or height -> negative_size. A negative zero is not negative.
//
// The refusal values match frame_2d_report.hpp (1, 2 and 3), so C3 can map them one to one.

namespace glintfx::draw2d {

// A half-open pixel box [x, x + w) x [y, y + h), top-left origin. Invariant: w >= 0 and h >= 0;
// a box with w == 0 or h == 0 is empty and is always the canonical {0,0,0,0} produced here.
struct clip_box {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t w = 0;
    std::int32_t h = 0;
};

// The box in GL terms: origin at the BOTTOM left, as glScissor takes it.
struct clip_scissor {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t w = 0;
    std::int32_t h = 0;
};

enum class clip_refusal : std::uint8_t {
    none = 0,
    not_a_number = 1,
    infinite = 2,
    negative_size = 3,
    unreducible = 4, // a shape the card cannot be given exactly (clip_shape.hpp)
};

// The result of snapping one rectangle: the box (empty when refused) and the reason (none when
// the input was valid, even if the box came out empty).
struct clip_snap {
    clip_box box;
    clip_refusal refusal = clip_refusal::none;
};

[[nodiscard]] clip_box empty_clip_box() noexcept;

// The whole surface, as a clip. The starting point of a frame. Extents below zero are treated as
// zero, so the result is always a valid box.
[[nodiscard]] clip_box surface_clip_box(std::int32_t width, std::int32_t height) noexcept;

[[nodiscard]] bool is_empty_clip(const clip_box &box) noexcept;

// Which refusal the rectangle earns, or none. Only the input is looked at, never the surface.
[[nodiscard]] clip_refusal refuse_rect(const gltfx_rect_screen &rect) noexcept;

// The first pixel index (or the end index) of one axis for an edge coordinate: ceil(edge - 0.5),
// clamped to [0, extent]. The edge must be finite (refuse_rect runs first).
[[nodiscard]] std::int32_t pixel_edge_index(double edge, std::int32_t extent) noexcept;

// The pixel box of a rectangle on a surface of width x height. Refused input gives the empty box
// with its reason; a valid rectangle gives its box, clamped to the surface.
[[nodiscard]] clip_snap snap_rect_to_pixels(const gltfx_rect_screen &rect, std::int32_t width,
                                            std::int32_t height) noexcept;

// The overlap of two boxes, exact in integer space: the result is empty when they do not meet.
[[nodiscard]] clip_box intersect_clip(const clip_box &outer, const clip_box &inner) noexcept;

// The scissor of a box on a surface of the given height: the y axis is flipped, because GL counts
// from the bottom. The empty box becomes the empty scissor {0,0,0,0}.
[[nodiscard]] clip_scissor to_gl_scissor(const clip_box &box, std::int32_t surface_height) noexcept;

} // namespace glintfx::draw2d
