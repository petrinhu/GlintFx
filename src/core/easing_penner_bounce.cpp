// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_penner.hpp"

// core/easing_penner_bounce.cpp - ANIM-EASING: the bounce ("quique") family. bounce_out is the
// "chega batendo" of TODO.md: four parabolic arcs, each one a quadratic in its own variable, with
// Penner's constants 7.5625 and 2.75. Plain arithmetic only.
namespace glintfx::penner {
namespace {

constexpr double k_bounce_coefficient = 7.5625;
constexpr double k_bounce_divisor = 2.75;

// One arc of bounce_out: a quadratic that touches `height` at `offset`.
double bounce_arc(double t, double offset, double height) noexcept {
    const double u = t - offset;
    return k_bounce_coefficient * u * u + height;
}

} // namespace

double bounce_out(double t) noexcept {
    if (t < 1.0 / k_bounce_divisor) {
        return k_bounce_coefficient * t * t;
    }
    if (t < 2.0 / k_bounce_divisor) {
        return bounce_arc(t, 1.5 / k_bounce_divisor, 0.75);
    }
    if (t < 2.5 / k_bounce_divisor) {
        return bounce_arc(t, 2.25 / k_bounce_divisor, 0.9375);
    }
    return bounce_arc(t, 2.625 / k_bounce_divisor, 0.984375);
}

double bounce_in(double t) noexcept { return 1.0 - bounce_out(1.0 - t); }

} // namespace glintfx::penner
