// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_bezier.hpp"

// core/easing_bezier.cpp - ANIM-EASING: the cubic-bezier() curve inside [0, 1].
//
// THE METHOD: x(s) = input is solved for the parameter s by bisection on [0, 1], a fixed 60
// steps. x(s) is non-decreasing because x1 and x2 are in [0, 1], so bisection always keeps the
// root. No derivative is used: near a point where x(s) is flat, Newton's step divides by a value
// close to zero, and bisection has no such step. 60 halvings reduce the interval below 1e-18.
// Plain arithmetic only: the result does not depend on a library function.
namespace glintfx {
namespace {

constexpr int k_bisection_steps = 60;

// One coordinate of the curve at parameter s, from its two control values a1 and a2.
double sample(double a1, double a2, double s) noexcept {
    const double inverse = 1.0 - s;
    return 3.0 * inverse * inverse * s * a1 + 3.0 * inverse * s * s * a2 + s * s * s;
}

// The parameter s in [0, 1] at which x(s) = x, for x in [0, 1].
double solve_parameter(double x1, double x2, double x) noexcept {
    double low = 0.0;
    double high = 1.0;
    for (int step = 0; step < k_bisection_steps; ++step) {
        const double middle = 0.5 * (low + high);
        if (sample(x1, x2, middle) < x) {
            low = middle;
        } else {
            high = middle;
        }
    }
    return 0.5 * (low + high);
}

} // namespace

double bezier_progress(const std::array<double, 4> &points, double input) noexcept {
    if (input < 0.0) {
        return bezier_below_zero(points, input);
    }
    if (input > 1.0) {
        return bezier_above_one(points, input);
    }
    const double s = solve_parameter(points[0], points[2], input);
    return sample(points[1], points[3], s);
}

} // namespace glintfx
