// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>

// core/easing.hpp - ANIM-EASING (design: the easing API review of
// 05/12/2026). Easing curves: a PURE function from a progress in time to a
// progress in value. No clock, no drawing, no operating system (GODS_LAWS.md GL-19). By
// construction: the core layer includes no platform header, so the curves have no operating system
// to call.
//
// THE CSS TEXT is https://www.w3.org/TR/css-easing-1/, read on 2026-12-05. That is a third-party
// fact; the behaviour below is checked by the tests named beside each claim.
//
// THE CURVES. The CSS Easing Level 1 set (linear, ease, ease-in, ease-out, ease-in-out,
// cubic-bezier(), steps()) and the Penner family (sine, quad, cubic, quart, quint, expo, circ,
// back, elastic, bounce; each with in, out and in-out). The CSS names and the Penner names are
// different curves: CSS ease-in is cubic-bezier(0.42, 0, 1, 1), not Penner cubic-in, proved by
// easing_test.cpp::named_curves_match_their_reference_within_tolerance.
//
// OUTSIDE [0, 1]. The input is followed past both ends as CSS Level 1 specifies for cubic-bezier()
// and steps(), proved by easing_test.cpp::bezier_extends_by_the_tangent_outside_the_unit_interval
// and easing_test.cpp::steps_outside_the_unit_interval_follows_the_css_algorithm. The Penner curves
// (sine to bounce, each with in, out and in-out) are not defined outside [0, 1], so a finite input
// below 0 gives exactly 0 and a finite input above 1 gives exactly 1, proved by
// easing_test.cpp::penner_curves_hold_their_ends_outside_the_unit_interval. An input that is not
// finite gives NaN, proved by easing_test.cpp::non_finite_input_gives_nan_for_every_curve.
//
// EXACT AT THE ENDS, FOR EVERY CURVE EXCEPT steps(): gltfx_easing_progress(e, 0) is 0 and
// (e, 1) is 1, compared with ==. Proved by:
// easing_test.cpp::every_curve_is_exact_at_both_ends_except_steps. The ends are part of the
// definition: next to them every named curve stays within 1e-7 of its end value, except expo and
// elastic (in, out and in-out), whose formulas miss the end value by at most 2^-10, proved by
// easing_test.cpp::every_curve_meets_its_ends_continuously_or_by_a_declared_jump.
//
// THE MIDDLE. A cubic-bezier() curve is solved by bisection on its parameter, a fixed number of
// steps and plain arithmetic. Its values are compared against independent references with a stated
// tolerance, never claimed bit for bit. Penner curves use sin, cos, pow and sqrt from the
// system's math library; their last bit can differ between libraries, so they are compared with a
// tolerance too. Proved by: easing_test.cpp::cubic_bezier_matches_reference_within_tolerance and
// easing_test.cpp::penner_curves_match_reference_within_tolerance.

namespace glintfx {

// Which curve. Adding a curve means adding its enumerator BEFORE `count`, here, and to the test's
// list (easing_test.cpp). `count` is not a curve: it is the sentinel that gltfx_easing_kind_count
// reads, so the number of curves follows the enum by itself. No gltfx_easing can carry `count`.
enum class gltfx_easing_kind : std::uint8_t {
    linear,
    css_ease,
    css_ease_in,
    css_ease_out,
    css_ease_in_out,
    cubic_bezier,
    steps,
    sine_in,
    sine_out,
    sine_in_out,
    quad_in,
    quad_out,
    quad_in_out,
    cubic_in,
    cubic_out,
    cubic_in_out,
    quart_in,
    quart_out,
    quart_in_out,
    quint_in,
    quint_out,
    quint_in_out,
    expo_in,
    expo_out,
    expo_in_out,
    circ_in,
    circ_out,
    circ_in_out,
    back_in,
    back_out,
    back_in_out,
    elastic_in,
    elastic_out,
    elastic_in_out,
    bounce_in,
    bounce_out,
    bounce_in_out,
    // The sentinel: the number of curves, not a curve (see gltfx_easing_kind_count).
    count,
};

// The number of curves: the value of the sentinel `count`. FROZEN for distribution together with
// the layout: a consumer may size an array by it. It moves by itself when a curve is added before
// `count`, and easing_test.cpp checks it against the list of every curve.
inline constexpr std::size_t gltfx_easing_kind_count =
    static_cast<std::size_t>(gltfx_easing_kind::count);

// Where the steps() jumps happen. The names are the CSS ones: jump-start, jump-end, jump-none,
// jump-both.
enum class gltfx_easing_jump : std::uint8_t {
    jump_start,
    jump_end,
    jump_none,
    jump_both,
};

// A guardable value: a curve, with its parameters already checked when it was built. It can only
// be built by the named constructors below, so an invalid value is not constructible.
//
// THE LAYOUT IS FROZEN FOR DISTRIBUTION: size 40 bytes and alignment 8, checked by the two
// static_asserts below. The layout is frozen: changing either value is an ABI change, signalled by
// the version (GL-19, the easing API review of 05/12/2026). A consumer may rely on it.
class gltfx_easing {
  public:
    // The linear curve.
    gltfx_easing() noexcept = default;

    [[nodiscard]] gltfx_easing_kind kind() const noexcept { return kind_; }
    // Meaningful only for steps(); jump_end for every other curve.
    [[nodiscard]] gltfx_easing_jump jump() const noexcept { return jump_; }
    // Meaningful only for steps(); zero for every other curve.
    [[nodiscard]] std::uint32_t steps() const noexcept { return steps_; }

    friend bool operator==(const gltfx_easing &, const gltfx_easing &) noexcept = default;

  private:
    // The one door for building and reading the private fields. Its definition lives in the
    // framework's private sources, which the consumer does not receive.
    friend struct easing_access;

    gltfx_easing_kind kind_ = gltfx_easing_kind::linear;
    gltfx_easing_jump jump_ = gltfx_easing_jump::jump_end;
    std::uint32_t steps_ = 0;
    // x1, y1, x2, y2 of cubic-bezier(); the four CSS names store their own points here too.
    std::array<double, 4> points_{};
};

static_assert(sizeof(gltfx_easing) == 40, "gltfx_easing layout is part of the ABI");
static_assert(alignof(gltfx_easing) == 8, "gltfx_easing layout is part of the ABI");

// The named constructors that cannot fail. Each one is a curve, with no parameters to check.
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_linear() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_css_ease() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_css_ease_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_css_ease_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_css_ease_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_sine_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_sine_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_sine_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quad_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quad_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quad_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_cubic_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_cubic_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_cubic_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quart_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quart_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quart_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quint_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quint_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_quint_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_expo_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_expo_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_expo_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_circ_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_circ_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_circ_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_back_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_back_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_back_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_elastic_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_elastic_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_elastic_in_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_bounce_in() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_bounce_out() noexcept;
[[nodiscard]] GLINTFX_API gltfx_easing gltfx_easing_bounce_in_out() noexcept;

// cubic-bezier(x1, y1, x2, y2), the CSS Level 1 form. x1 and x2 must be in [0, 1]; y1 and y2 may
// be any finite value (CSS: the curve may overshoot). Refused with invalid_argument and the name of
// the field: "x1", "x2" (out of [0, 1] or not finite), "y1", "y2" (not finite).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_easing>
gltfx_easing_cubic_bezier(double x1, double y1, double x2, double y2) noexcept;

// steps(steps, jump), the CSS Level 1 form without its before flag (step 3 of the CSS algorithm,
// which needs the animation clock that this pure function does not have), so every input is read as
// CSS reads it when that flag is clear, proved by
// easing_test.cpp::steps_jump_at_its_positions_and_holds_between_them. Refused with
// invalid_argument and the name of the field: "steps" (zero, or fewer than two with jump_none),
// "jump" (a value this build does not know).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_easing>
gltfx_easing_steps(std::uint32_t steps, gltfx_easing_jump jump) noexcept;

// The progress of `easing` at `input`. Total: it never fails and never throws. An input that is
// not finite gives NaN. Otherwise see the header comment for the ends and the outside of [0, 1].
[[nodiscard]] GLINTFX_API double gltfx_easing_progress(const gltfx_easing &easing,
                                                       double input) noexcept;

} // namespace glintfx
