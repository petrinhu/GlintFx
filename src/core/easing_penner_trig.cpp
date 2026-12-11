// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/easing_penner.hpp"

#include <cmath>
#include <numbers>

// core/easing_penner_trig.cpp - ANIM-EASING: the Penner families that need a library function
// (sine: cos and sin; exponential: pow; circular: sqrt; elastic: pow and sin). Their last bit can
// differ between math libraries, which is why the tests compare them with a stated tolerance and
// the public text never promises identical bits for them.
namespace glintfx::penner {
namespace {

constexpr double k_elastic_period = 0.3;                   // Penner's standard p
constexpr double k_elastic_shift = k_elastic_period / 4.0; // s = p / 4, amplitude 1

// The angular factor of the elastic curves: 2 pi / p.
double elastic_frequency() noexcept { return 2.0 * std::numbers::pi / k_elastic_period; }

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
double elastic_in(double t) noexcept {
    return -std::pow(2.0, 10.0 * (t - 1.0)) *
           std::sin((t - 1.0 - k_elastic_shift) * elastic_frequency());
}
double elastic_out(double t) noexcept {
    return std::pow(2.0, -10.0 * t) * std::sin((t - k_elastic_shift) * elastic_frequency()) + 1.0;
}

} // namespace glintfx::penner
