// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_penner.hpp"

// core/easing_penner_poly.cpp - ANIM-EASING: the polynomial Penner families (quadratic, cubic,
// quartic, quintic) and back. Plain multiplication only: no library function, so the result is
// the same on every system except for the rounding of each operation.
//
// BACK. The published back curves (Penner; the forms as printed in easings.net,
// src/easings/easingsFunctions.ts, read on 2026-12-19) use s = 1.70158 for in and out, and
// s * 1.525 for in-out. The in-out is NOT the in and out combined by combine_in_out: each of its
// halves uses the in-out overshoot. back_in_with and back_out_with take the overshoot as a
// parameter, so the in-out reuses the same formulas with the other s.
namespace glintfx::penner {
namespace {

constexpr double k_back_overshoot = 1.70158;   // Penner's standard s for back
constexpr double k_back_in_out_factor = 1.525; // Penner's in-out s = standard s * 1.525

double back_in_with(double t, double s) noexcept { return (s + 1.0) * t * t * t - s * t * t; }
double back_out_with(double t, double s) noexcept {
    const double u = t - 1.0;
    return u * u * ((s + 1.0) * u + s) + 1.0;
}

} // namespace

double quad_in(double t) noexcept { return t * t; }
double quad_out(double t) noexcept { return t * (2.0 - t); }
double cubic_in(double t) noexcept { return t * t * t; }
double cubic_out(double t) noexcept {
    const double u = t - 1.0;
    return u * u * u + 1.0;
}
double quart_in(double t) noexcept { return t * t * t * t; }
double quart_out(double t) noexcept {
    const double u = t - 1.0;
    return 1.0 - u * u * u * u;
}
double quint_in(double t) noexcept { return t * t * t * t * t; }
double quint_out(double t) noexcept {
    const double u = t - 1.0;
    return u * u * u * u * u + 1.0;
}
double back_in(double t) noexcept { return back_in_with(t, k_back_overshoot); }
double back_out(double t) noexcept { return back_out_with(t, k_back_overshoot); }
double back_in_out(double t) noexcept {
    constexpr double s = k_back_overshoot * k_back_in_out_factor;
    if (t < 0.5) {
        return 0.5 * back_in_with(2.0 * t, s);
    }
    return 0.5 * back_out_with(2.0 * t - 1.0, s) + 0.5;
}

} // namespace glintfx::penner
