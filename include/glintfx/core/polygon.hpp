// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>

// core/polygon.hpp. The outlines of one polygon in WORLD space: one list of
// points, and the place where each outline ends in that list. A value type, like
// gltfx_segment_world: its layout is the contract. It only borrows
// its points: fill_polygon() reads both spans only during the call and never keeps them, so the
// memory can be reused as soon as the call returns. Pure data: no drawing, no graphics card, no
// operating system.

namespace glintfx {

// Read by fill_polygon() (renderer_2d.hpp), under the rules of its comment. The struct and
// the convention of the list (closing by itself, end-exclusive contour_ends, the empty
// list meaning one outline) are fixed by recorded design decisions.
//
// `points`: every point of every outline, in order. Each outline closes by itself: its last point
// is joined to its first. Repeating the first point at the end is accepted and changes nothing.
// Repeated points, collinear points and overlapping edges are accepted. The direction of an outline
// (clockwise or counter-clockwise) is free. gltfx_fill_rule says when the direction matters.
//
// `contour_ends`: where each outline ends, as an index into `points`, the end exclusive. The first
// outline is points[0 .. contour_ends[0]), the second is points[contour_ends[0] ..
// contour_ends[1]), and so on. An EMPTY list means ONE outline made of all the points. A list that
// is not empty must not decrease, and its last value must equal points.size(). Two equal values in
// a row make an empty outline: it is accepted and has no effect. An outline of fewer than three
// points, or of zero area, covers no pixel and is not refused.
struct gltfx_polygon_world {
    std::span<const gltfx_vec2_world> points;
    std::span<const std::uint32_t> contour_ends;
};

} // namespace glintfx
