// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_penner.hpp"

#include <cmath>
#include <numbers>

// core/easing_penner_trig.cpp - ANIM-EASING: the Penner families that need a library function
// (sine: cos and sin; exponential: pow; circular: sqrt; elastic: pow and sin). Their last bit can
// differ between math libraries, which is why the tests compare them with a stated tolerance and
// the public text never promises identical bits for them.
//
// ELASTIC. The published elastic curves (Penner; easings.net, src/easings/easingsFunctions.ts,
// read on 2026-12-19) use amplitude 1 and period p, with the shift s = p / 4. The in and out use
// p = 0.3. The in-out uses p = 0.3 * 1.5 = 0.45, so it is NOT the in and out combined by
// combine_in_out: its halves are the in and out evaluated with the in-out period.
namespace glintfx::penner {
namespace {

constexpr double k_elastic_period = 0.3;              // Penner's standard p
constexpr double k_elastic_in_out_period = 0.3 * 1.5; // Penner's in-out p

// The elastic in and out with a period p, shift s = p / 4, amplitude 1.
double elastic_in_with(double t, double period) noexcept {
    const double shift = period / 4.0;
    return -std::pow(2.0, 10.0 * (t - 1.0)) *
           std::sin((t - 1.0 - shift) * 2.0 * std::numbers::pi / period);
}
double elastic_out_with(double t, double period) noexcept {
    const double shift = period / 4.0;
    return std::pow(2.0, -10.0 * t) * std::sin((t - shift) * 2.0 * std::numbers::pi / period) + 1.0;
}

} // namespace

double sine_in(double t) noexcept { return 1.0 - std::cos(t * std::numbers::pi / 2.0); }
double sine_out(double t) noexcept { return std::sin(t * std::numbers::pi / 2.0); }
double expo_in(double t) noexcept { return std::pow(2.0, 10.0 * (t - 1.0)); }
double expo_out(double t) noexcept { return 1.0 - std::pow(2.0, -10.0 * t); }
double circ_in(double t) noexcept { return 1.0 - std::sqrt(1.0 - t * t); }
double circ_out(double t) noexcept {
    const double u = t - 1.0;
    return std::sqrt(1.0 - u * u);
}
double elastic_in(double t) noexcept { return elastic_in_with(t, k_elastic_period); }
double elastic_out(double t) noexcept { return elastic_out_with(t, k_elastic_period); }
double elastic_in_out(double t) noexcept {
    if (t < 0.5) {
        return 0.5 * elastic_in_with(2.0 * t, k_elastic_in_out_period);
    }
    return 0.5 * elastic_out_with(2.0 * t - 1.0, k_elastic_in_out_period) + 0.5;
}

} // namespace glintfx::penner
