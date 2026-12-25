// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_piece.hpp"

// draw2d/sweep_side.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E6 to E8). The side of a
// sweep point against an active segment, the order of the segments that pass through that point,
// and the two comparators the status tree (draw2d/sweep_status_tree.hpp) calls. The segments are
// the wave's pieces, and the index of a segment is its id (E1). The sweep point is a stored point,
// or the exact crossing of two segments, which is never rounded (E2). Signs: +1 above a segment, -1
// below it, 0 on it. A vertical segment answers 0 against any point, and it sorts last on the right
// and first on the left (E10). Pure: no allocation, no operating system. Every exact predicate call
// adds one to the cost counter `predicate_calls` (D-WP1-0280); a call answered without a predicate
// adds nothing.
namespace glintfx::draw2d {

// The sweep point: a stored point (is_crossing false, `at`), or the exact crossing of segments s
// and t.
struct sweep_point {
    bool is_crossing = false;
    glintfx::gltfx_vec2_world at{};
    std::uint32_t s = 0;
    std::uint32_t t = 0;
};

// What the functions of this file read. `predicate_calls` must not be null.
struct sweep_side_view {
    const polygon_piece *segs = nullptr;
    std::uint64_t *predicate_calls = nullptr;
};

// Side of the point against segment u: +1 above, -1 below, 0 on it or when u is vertical. When the
// point is the crossing of s and t and u is s or t, the answer is 0 with no predicate call.
[[nodiscard]] int side_of_point(sweep_side_view view, const sweep_point &p,
                                std::uint32_t u) noexcept;

// Order of x and y just to the right of the sweep point, for segments that both pass through it:
// x is below y when the direction of x turns clockwise into that of y. A tie of collinear segments
// goes to the smaller id. A vertical segment is the last one.
[[nodiscard]] bool dir_less_right(sweep_side_view view, std::uint32_t x, std::uint32_t y) noexcept;

// The same order just to the left of the point: the mirror of dir_less_right, with the same tie on
// the smaller id. A vertical segment is the first one.
[[nodiscard]] bool dir_less_left(sweep_side_view view, std::uint32_t x, std::uint32_t y) noexcept;

// The comparator context of the status tree: the view and the sweep point.
struct sweep_cmp_context {
    sweep_side_view view;
    sweep_point point;
};

// status_compare for an insertion at the point: negative when x goes left of u. Uses the side of
// the point against u, and dir_less_right when the point is on u. Never 0 for two different ids.
[[nodiscard]] int cmp_insert(const void *context, std::uint32_t x, std::uint32_t u) noexcept;

// status_compare for a deletion at the point: the same, with dir_less_left.
[[nodiscard]] int cmp_delete(const void *context, std::uint32_t x, std::uint32_t u) noexcept;

} // namespace glintfx::draw2d
