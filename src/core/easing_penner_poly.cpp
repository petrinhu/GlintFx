// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/easing_penner.hpp"

// core/easing_penner_poly.cpp - ANIM-EASING: the polynomial Penner families (quadratic, cubic,
// quartic, quintic) and back. Plain multiplication only: no library function, so the result is
// the same on every system except for the rounding of each operation.
namespace glintfx::penner {
namespace {

constexpr double k_back_overshoot = 1.70158; // Penner's standard s for back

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
double back_in(double t) noexcept {
    return (k_back_overshoot + 1.0) * t * t * t - k_back_overshoot * t * t;
}
double back_out(double t) noexcept {
    const double u = t - 1.0;
    return u * u * ((k_back_overshoot + 1.0) * u + k_back_overshoot) + 1.0;
}

} // namespace glintfx::penner
