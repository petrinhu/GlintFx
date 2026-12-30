// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>

// draw2d/clip_shape.hpp - R2D-CLIP-SHAPE, slice F1: the pure atoms of a turned, rounded clip shape
// in pixels. No GL, no memory, no exception: every function is noexcept and deterministic.
// Internal, not frozen ABI (the public API arrives in F4).
//
// THE SHAPE. An axis-aligned rectangle {x, y, w, h} in screen pixels (origin top left, y down),
// four corners with a horizontal and a vertical radius each (order: top_left, top_right,
// bottom_right, bottom_left), a turn in radians about the rectangle's centre, and an edge mode.
//   - THE TURN follows gltfx_transform (mat3.cpp): a point (lx, ly) relative to the centre lands
//     at (lx cos t - ly sin t, lx sin t + ly cos t). Worked example: the top right corner (100, 0)
//     of a 100 x 60 rectangle at (0, 0) has offset (50, -30) from its centre (50, 30); turned 90
//     degrees it lands at (80, 80).
//   - AN EDGE is smooth (value 0, the default) or hard. A hard pixel is inside when its CENTRE is
//     inside. A smooth pixel gets coverage clamp(0.5 - d, 0, 1), where d is the signed distance in
//     pixels from its centre to the edge, positive outside.
//   - RADII follow CSS: a zero radius on either axis makes a square corner; when two radii on one
//     side do not fit, every radius is multiplied by f = min(side / sum) (CSS Backgrounds 3).
//   - REFUSAL: clip_shape_is_valid() is false for any NaN or infinity, and for a negative width,
//     height or radius. Zero width or height is valid: it is an empty shape.
//   - HUGE VALUES: the distance is taken in the centred frame of the shape, so precision needs
//     values near the surface. clip_shape_reduce_for_surface() brings a shape to a
//     bounded frame without moving any edge that is visible; a shape it cannot reduce says so.
//
// The distance functions take a FITTED shape (clip_shape_fitted). The caller fits once.

namespace glintfx::draw2d {

// The largest corner radius, in pixels, that is sent to the card: the same on every surface
// (leader, 28/12/2026). The card's single precision stays within a few hundredths of a pixel at
// this size; draw2d_clip_parity_test P21 reads it back.
inline constexpr double clip_shape_radius_ceiling = 65536.0;

enum class clip_shape_edge : std::uint8_t {
    smooth = 0,
    hard = 1,
};

struct clip_shape_radius {
    double rx = 0.0;
    double ry = 0.0;
};

struct clip_shape_corners {
    clip_shape_radius top_left{};
    clip_shape_radius top_right{};
    clip_shape_radius bottom_right{};
    clip_shape_radius bottom_left{};
};

// A value-initialised shape is the empty smooth shape: every field is zero and the edge is smooth.
struct clip_shape {
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;
    clip_shape_corners corners{};
    double turn_radians = 0.0;
    clip_shape_edge edge = clip_shape_edge::smooth;
};

// The axis-aligned box that bounds the shape, in double. For a smooth edge it is grown by 0.5 px
// on each side, so the band of partial coverage is never cut by the scissor.
struct clip_shape_extent {
    double x0 = 0.0;
    double y0 = 0.0;
    double x1 = 0.0;
    double y1 = 0.0;
};

// False for any NaN or infinity, and for a negative width, height or radius. Negative zero is
// not negative.
[[nodiscard]] bool clip_shape_is_valid(const clip_shape &shape) noexcept;

// The shape with its radii fitted by CSS: square corners where an axis is zero, then the scale f.
// The input must be valid.
[[nodiscard]] clip_shape clip_shape_fitted(const clip_shape &shape) noexcept;

// The bounding box of a fitted, valid shape, exact for its turn.
[[nodiscard]] clip_shape_extent clip_shape_bounds(const clip_shape &fitted) noexcept;

// Signed distance in pixels from the point (px, py) to the edge of a fitted, valid shape.
// Positive outside, negative inside. A NaN point gives NaN.
[[nodiscard]] double clip_shape_signed_distance(const clip_shape &fitted, double px,
                                                double py) noexcept;

// Coverage of the pixel whose centre is (px, py): 1 or 0 for a hard edge, clamp(0.5 - d, 0, 1)
// for a smooth one. Fail closed: a coverage the atom cannot compute (NaN) is 0, never a paint.
[[nodiscard]] float clip_shape_coverage(const clip_shape &fitted, double px, double py) noexcept;

// Brings a fitted, valid shape into the frame of a surface of surface_w x surface_h pixels. With
// reach = 2 * clip_shape_radius_ceiling + 2, an axis-aligned shape has its edges clamped to
// [-reach, surface + reach]. A turned shape is clamped in its own frame, to the surface box grown
// by reach on each end; the proof is in clip_shape.cpp. Every pixel of the surface keeps its
// coverage up to the rounding of the local frame. A shape wholly beyond the surface becomes a shape
// of no area. Returns false, and leaves the shape untouched, when a radius is above the ceiling, or
// when a turned shape has a magnitude above 2^21 px, a declared limit of precision.
[[nodiscard]] bool clip_shape_reduce_for_surface(clip_shape &shape, double surface_w,
                                                 double surface_h) noexcept;

} // namespace glintfx::draw2d
