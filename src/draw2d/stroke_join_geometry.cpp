// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/stroke_join_geometry.hpp"

#include <algorithm>
#include <cmath>

// draw2d/stroke_join_geometry.cpp - R2D-STROKE-PATH, fatia S1: the functions of
// stroke_join_geometry.hpp. Each one is a single step of the join; the products of the directions
// are computed in the same order every time, so the same corner gives the same bits on every system
// (GL-04), with -ffp-contract=off already set for the whole library.
namespace glintfx::draw2d {

namespace {

constexpr std::uint32_t k_max_round_steps = 512U;

[[nodiscard]] double cross_of(join_unit a, join_unit b) noexcept {
    return (a.x * b.y) - (a.y * b.x);
}

[[nodiscard]] double dot_of(join_unit a, join_unit b) noexcept { return (a.x * b.x) + (a.y * b.y); }

// The angle between the directions, in [0, pi]. The dot product is clamped first, so rounding
// that lands a hair past 1 or -1 does not make acos return NaN; a NaN dot stays NaN.
[[nodiscard]] double turn_angle(const join_corner &corner) noexcept {
    const double dot = dot_of(corner.in, corner.out);
    if (std::isnan(dot)) {
        return dot;
    }
    return std::acos(std::clamp(dot, -1.0, 1.0));
}

// The outer normal of a direction, scaled by the half width: the offset of the vertex towards the
// outer side. (-dy, dx) is the normal of the plan, and `side` flips it to the outside of the turn.
[[nodiscard]] join_point offset_of(const join_corner &corner, join_unit dir) noexcept {
    const double k = outer_side(corner) * corner.half_width;
    return join_point{corner.vertex.x - (k * dir.y), corner.vertex.y + (k * dir.x)};
}

} // namespace

join_kind resolve_join_kind(const join_corner &corner, join_style style,
                            double miter_limit) noexcept {
    const double cross = cross_of(corner.in, corner.out);
    const double dot = dot_of(corner.in, corner.out);
    if (cross == 0.0 && dot > 0.0) {
        return join_kind::none;
    }
    if (style == join_style::bevel) {
        return join_kind::bevel;
    }
    if (style == join_style::round) {
        return join_kind::round;
    }
    // A reversal has no miter tip: the cross product is exactly 0 and the dot product is negative.
    // It is decided here by both products, never by the dot alone.
    if (cross == 0.0 && dot < 0.0) {
        return join_kind::bevel;
    }
    // Otherwise the ratio of the miter is 1 / cos(turn / 2), so it is at most the limit exactly
    // when limit^2 * (1 + dot) >= 2. A NaN limit makes the comparison false: a bevel.
    const bool within = (miter_limit * miter_limit * (1.0 + dot)) >= 2.0;
    return within ? join_kind::miter : join_kind::bevel;
}

double outer_side(const join_corner &corner) noexcept {
    return cross_of(corner.in, corner.out) > 0.0 ? -1.0 : 1.0;
}

join_point outer_point(const join_corner &corner, join_unit dir) noexcept {
    return offset_of(corner, dir);
}

join_point miter_tip(const join_corner &corner) noexcept {
    const double dot = dot_of(corner.in, corner.out);
    const double denominator = 1.0 + dot;
    if (!(denominator > 0.0)) {
        return corner.vertex;
    }
    // The bisector of the two outer normals, (n1 + n2) / (1 + dot), scaled by the half width.
    const double k = outer_side(corner) * corner.half_width / denominator;
    return join_point{corner.vertex.x - (k * (corner.in.y + corner.out.y)),
                      corner.vertex.y + (k * (corner.in.x + corner.out.x))};
}

std::uint32_t round_step_count(const join_corner &corner, double max_step) noexcept {
    const double angle = turn_angle(corner);
    if (!(angle > 0.0) || !(max_step > 0.0)) {
        return 0U;
    }
    const double exact = std::ceil(angle / max_step);
    if (!(exact < static_cast<double>(k_max_round_steps))) {
        return k_max_round_steps;
    }
    return std::max(1U, static_cast<std::uint32_t>(exact));
}

join_point round_arc_point(const join_corner &corner, std::uint32_t steps,
                           std::uint32_t index) noexcept {
    if (index == 0U) {
        return offset_of(corner, corner.in);
    }
    if (index >= steps) {
        return offset_of(corner, corner.out);
    }
    // Rotate the outer normal of `in` by the share of the turn that index stands for. The sweep
    // runs against the outer side, so it passes ahead of the corner (through `in`) on a reversal.
    const double sweep = -outer_side(corner) * turn_angle(corner) *
                         (static_cast<double>(index) / static_cast<double>(steps));
    const double k = outer_side(corner);
    const join_unit normal{-k * corner.in.y, k * corner.in.x};
    const double c = std::cos(sweep);
    const double s = std::sin(sweep);
    return join_point{corner.vertex.x + (corner.half_width * ((c * normal.x) - (s * normal.y))),
                      corner.vertex.y + (corner.half_width * ((s * normal.x) + (c * normal.y)))};
}

} // namespace glintfx::draw2d
