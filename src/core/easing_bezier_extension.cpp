// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_bezier.hpp"

// core/easing_bezier_extension.cpp - ANIM-EASING: the cubic-bezier() curve outside [0, 1], by the
// tangent at the nearest end (CSS Easing Level 1, section 2.2.1, read 05/12/2026 from
// https://raw.githubusercontent.com/w3c/csswg-drafts/main/css-easing-1/Overview.bs). A tangent
// through P0 and P1 when x1 > 0, else through P0 and P2 when x2 > 0, else the constant 0.
namespace glintfx {

double bezier_below_zero(const std::array<double, 4> &points, double input) noexcept {
    if (points[0] > 0.0) {
        return input * (points[1] / points[0]);
    }
    if (points[2] > 0.0) {
        return input * (points[3] / points[2]);
    }
    return 0.0;
}

// Symmetric: a tangent through P3 and P2 when x2 < 1, else through P3 and P1 when x1 < 1, else
// the constant 1.
double bezier_above_one(const std::array<double, 4> &points, double input) noexcept {
    if (points[2] < 1.0) {
        return 1.0 + (input - 1.0) * ((1.0 - points[3]) / (1.0 - points[2]));
    }
    if (points[0] < 1.0) {
        return 1.0 + (input - 1.0) * ((1.0 - points[1]) / (1.0 - points[0]));
    }
    return 1.0;
}

} // namespace glintfx
