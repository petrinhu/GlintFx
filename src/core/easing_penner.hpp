// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/easing.hpp>

// core/easing_penner.hpp - ANIM-EASING: the Penner families, one in-curve and one out-curve each;
// the in-out of each is the generic combination (combine_in_out) or, for back and elastic, its own
// formula. The formulas are the standard ones
// (sine, quadratic, cubic, quartic, quintic, exponential, circular, back, elastic, bounce) with
// the standard constants: back overshoot 1.70158, elastic amplitude 1, period 0.3. The back and
// elastic in-outs use their own constants (back s * 1.525, elastic period 0.45), so they are not
// combine_in_out of their in and out. Outside [0, 1]
// the choice by kind holds the curve at its ends (penner_progress, easing_penner_dispatch.cpp); the
// entry point gives the two ends exactly (easing.cpp). Internal, not frozen ABI; each atom is one
// formula (GL-17), in the file of its family.
namespace glintfx {

// The Penner curve of `kind` at `input` (easing_penner_dispatch.cpp). NaN for a kind that is not a
// Penner kind; the caller (easing_dispatch.cpp) only passes Penner kinds.
[[nodiscard]] double penner_progress(gltfx_easing_kind kind, double input) noexcept;

} // namespace glintfx

namespace glintfx::penner {

using unit_curve = double (*)(double) noexcept;

// Polynomial and back (easing_penner_poly.cpp).
double quad_in(double t) noexcept;
double quad_out(double t) noexcept;
double cubic_in(double t) noexcept;
double cubic_out(double t) noexcept;
double quart_in(double t) noexcept;
double quart_out(double t) noexcept;
double quint_in(double t) noexcept;
double quint_out(double t) noexcept;
double back_in(double t) noexcept;
double back_out(double t) noexcept;
double back_in_out(double t) noexcept;

// Trigonometric, exponential, circular and elastic (easing_penner_trig.cpp).
double sine_in(double t) noexcept;
double sine_out(double t) noexcept;
double expo_in(double t) noexcept;
double expo_out(double t) noexcept;
double circ_in(double t) noexcept;
double circ_out(double t) noexcept;
double elastic_in(double t) noexcept;
double elastic_out(double t) noexcept;
double elastic_in_out(double t) noexcept;

// Bounce (easing_penner_bounce.cpp).
double bounce_in(double t) noexcept;
double bounce_out(double t) noexcept;

// The in-out of a generic family: the first half is `in` stretched over [0, 1/2], the second half
// is `out` stretched over [1/2, 1], each scaled to half the height. back and elastic have their own
// in-out (above), and the dispatch table holds the right one for each family.
inline double combine_in_out(unit_curve in, unit_curve out, double t) noexcept {
    if (t < 0.5) {
        return 0.5 * in(2.0 * t);
    }
    return 0.5 * out(2.0 * t - 1.0) + 0.5;
}

} // namespace glintfx::penner
