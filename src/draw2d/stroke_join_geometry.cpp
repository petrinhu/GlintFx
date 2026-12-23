// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/stroke_join_geometry.hpp"

// draw2d/stroke_join_geometry.cpp - R2D-STROKE-PATH, fatia S1 (red stub: compiles, does not join).
namespace glintfx::draw2d {

join_kind resolve_join_kind(const join_corner &, join_style, double) noexcept {
    return join_kind::none;
}

double outer_side(const join_corner &) noexcept { return 1.0; }

join_point outer_point(const join_corner &, join_unit) noexcept { return {}; }

join_point miter_tip(const join_corner &) noexcept { return {}; }

std::uint32_t round_step_count(const join_corner &, double) noexcept { return 0U; }

join_point round_arc_point(const join_corner &, std::uint32_t, std::uint32_t) noexcept {
    return {};
}

} // namespace glintfx::draw2d
