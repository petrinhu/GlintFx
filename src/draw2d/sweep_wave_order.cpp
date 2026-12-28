// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/sweep_wave_order.hpp"

#include "draw2d/crossing_order.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"

namespace glintfx::draw2d {

namespace {

const polygon_piece &segment_of(const sweep_side_view &view, std::uint32_t id) noexcept {
    return view.segs[id];
}

// Sign of the crossing of the pair `point` minus the stored point `p`.
int crossing_minus_stored(sweep_side_view view, const sweep_point &crossing,
                          glintfx::gltfx_vec2_world p) noexcept {
    const polygon_piece &s = segment_of(view, crossing.s);
    const polygon_piece &t = segment_of(view, crossing.t);
    return compare_crossing_to_point(s.left, s.right, t.left, t.right, p);
}

int compare_two_crossings(sweep_side_view view, const sweep_point &x,
                          const sweep_point &y) noexcept {
    const polygon_piece &s = segment_of(view, x.s);
    const polygon_piece &t = segment_of(view, x.t);
    const polygon_piece &u = segment_of(view, y.s);
    const polygon_piece &w = segment_of(view, y.t);
    return compare_crossing_points(s.left, s.right, t.left, t.right, u.left, u.right, w.left,
                                   w.right);
}

int compare_stored_points(glintfx::gltfx_vec2_world p, glintfx::gltfx_vec2_world q) noexcept {
    if (same_point(p, q)) {
        return 0;
    }
    return point_before(p, q) ? -1 : 1;
}

int event_rank(sweep_event_kind kind) noexcept { return static_cast<int>(kind); }

} // namespace

sweep_point event_point(sweep_side_view view, const sweep_event &event) noexcept {
    sweep_point point;
    if (event.kind == sweep_event_kind::crossing) {
        point.is_crossing = true;
        point.s = event.a;
        point.t = event.b;
        return point;
    }
    const polygon_piece &segment = segment_of(view, event.a);
    point.at = event.kind == sweep_event_kind::start ? segment.left : segment.right;
    return point;
}

int compare_sweep_points(sweep_side_view view, const sweep_point &x,
                         const sweep_point &y) noexcept {
    if (!x.is_crossing && !y.is_crossing) {
        return compare_stored_points(x.at, y.at);
    }
    if (x.is_crossing && y.is_crossing) {
        return compare_two_crossings(view, x, y);
    }
    if (x.is_crossing) {
        return crossing_minus_stored(view, x, y.at);
    }
    return -crossing_minus_stored(view, y, x.at);
}

bool sweep_event_before(const void *context, const sweep_event &x, const sweep_event &y) noexcept {
    const auto &view = *static_cast<const sweep_side_view *>(context);
    const int sign = compare_sweep_points(view, event_point(view, x), event_point(view, y));
    if (sign != 0) {
        return sign < 0;
    }
    if (x.kind != y.kind) {
        return event_rank(x.kind) < event_rank(y.kind);
    }
    if (x.a != y.a) {
        return x.a < y.a;
    }
    return x.b < y.b;
}

} // namespace glintfx::draw2d
