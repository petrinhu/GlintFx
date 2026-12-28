// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/sweep_side.hpp"

#include <glintfx/core/vec2.hpp>

#include "draw2d/crossing_order.hpp"
#include "draw2d/exact_cross.hpp"

namespace glintfx::draw2d {

namespace {

bool is_vertical(const polygon_piece &segment) noexcept {
    return segment.left.x == segment.right.x;
}

// Every exact predicate call goes through here, so the counter cannot miss one (D-WP1-0280).
void count_call(sweep_side_view view) noexcept { ++*view.predicate_calls; }

// Side of a stored point against u: the sign of (u.right - u.left) x (p - u.left), exactly.
int side_of_stored_point(sweep_side_view view, gltfx_vec2_world p, std::uint32_t u) noexcept {
    const polygon_piece &us = view.segs[u];
    count_call(view);
    return exact_cross(us.left, us.right, us.left, p).sign;
}

// Side of the crossing of s and t against u. The caller has ruled out u == s and u == t.
int side_of_crossing_point(sweep_side_view view, const sweep_point &p, std::uint32_t u) noexcept {
    const polygon_piece &ss = view.segs[p.s];
    const polygon_piece &ts = view.segs[p.t];
    const polygon_piece &us = view.segs[u];
    count_call(view);
    return side_of_crossing(ss.left, ss.right, ts.left, ts.right, us.left, us.right);
}

// Turn from the direction of x to the direction of y: positive when y is counter-clockwise of x.
int direction_turn(sweep_side_view view, std::uint32_t x, std::uint32_t y) noexcept {
    const polygon_piece &xs = view.segs[x];
    const polygon_piece &ys = view.segs[y];
    count_call(view);
    return exact_cross(xs.left, xs.right, ys.left, ys.right).sign;
}

} // namespace

int side_of_point(sweep_side_view view, const sweep_point &p, std::uint32_t u) noexcept {
    if (is_vertical(view.segs[u])) {
        return 0;
    }
    if (!p.is_crossing) {
        return side_of_stored_point(view, p.at, u);
    }
    if (u == p.s || u == p.t) {
        return 0;
    }
    return side_of_crossing_point(view, p, u);
}

bool dir_less_right(sweep_side_view view, std::uint32_t x, std::uint32_t y) noexcept {
    const bool vx = is_vertical(view.segs[x]);
    const bool vy = is_vertical(view.segs[y]);
    if (vx && vy) {
        return x < y;
    }
    if (vx || vy) {
        return vy; // a vertical segment is last on the right
    }
    const int turn = direction_turn(view, x, y);
    if (turn != 0) {
        return turn > 0;
    }
    return x < y;
}

bool dir_less_left(sweep_side_view view, std::uint32_t x, std::uint32_t y) noexcept {
    const bool vx = is_vertical(view.segs[x]);
    const bool vy = is_vertical(view.segs[y]);
    if (vx && vy) {
        return x < y;
    }
    if (vx || vy) {
        return vx; // a vertical segment is first on the left
    }
    const int turn = direction_turn(view, x, y);
    if (turn != 0) {
        return turn < 0;
    }
    return x < y;
}

int cmp_insert(const void *context, std::uint32_t x, std::uint32_t u) noexcept {
    const auto &c = *static_cast<const sweep_cmp_context *>(context);
    const int side = side_of_point(c.view, c.point, u);
    if (side != 0) {
        return side;
    }
    return dir_less_right(c.view, x, u) ? -1 : 1;
}

int cmp_delete(const void *context, std::uint32_t x, std::uint32_t u) noexcept {
    const auto &c = *static_cast<const sweep_cmp_context *>(context);
    const int side = side_of_point(c.view, c.point, u);
    if (side != 0) {
        return side;
    }
    return dir_less_left(c.view, x, u) ? -1 : 1;
}

} // namespace glintfx::draw2d
