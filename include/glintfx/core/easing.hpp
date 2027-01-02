// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>

// core/easing.hpp (design: the easing API review of
// 05/12/2026). Easing curves: a PURE function from a progress in time to a
// progress in value. No clock, no drawing, no operating system. By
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

// Which curve. The numbers are EXPLICIT and NEVER MOVE: a curve keeps its number for ever, and a
// new curve takes the next free number at the END of the list (the rule of the public lists: never
// renumbered, never reused). There is no sentinel in this enum: no gltfx_easing_kind is a count.
// Three rules for the consumer, so that a curve number this build does not know is never undefined
// behaviour:
//   1. A newer version adds curves at the end. A value that comes from it can carry a number this
//      build does not know, so a switch over this enum in the consumer's code needs a `default:`
//      branch, the one that handles the numbers this build does not have.
//   2. A number is KNOWN by the library in use if and only if it is below
//      gltfx_easing_kind_count(). The numbers are dense and never reused, so that test is exact.
//   3. gltfx_easing_progress() of an unknown curve gives NaN in every build, Debug included, at
//      every input. It never aborts the consumer's process.
// Adding a curve here means adding its enumerator at the end, and to the test's list
// (easing_test.cpp).
enum class gltfx_easing_kind : std::uint8_t {
    linear = 0,
    css_ease = 1,
    css_ease_in = 2,
    css_ease_out = 3,
    css_ease_in_out = 4,
    cubic_bezier = 5,
    steps = 6,
    sine_in = 7,
    sine_out = 8,
    sine_in_out = 9,
    quad_in = 10,
    quad_out = 11,
    quad_in_out = 12,
    cubic_in = 13,
    cubic_out = 14,
    cubic_in_out = 15,
    quart_in = 16,
    quart_out = 17,
    quart_in_out = 18,
    quint_in = 19,
    quint_out = 20,
    quint_in_out = 21,
    expo_in = 22,
    expo_out = 23,
    expo_in_out = 24,
    circ_in = 25,
    circ_out = 26,
    circ_in_out = 27,
    back_in = 28,
    back_out = 29,
    back_in_out = 30,
    elastic_in = 31,
    elastic_out = 32,
    elastic_in_out = 33,
    bounce_in = 34,
    bounce_out = 35,
    bounce_in_out = 36,
};

// The number of curves in this build of the library. An exported function, not a constant: the
// value is the one of the binary the consumer is running against, so a consumer that sizes a table
// by it never bakes a number into its own binary. easing_test.cpp checks it against the list of
// every curve.
[[nodiscard]] GLINTFX_API std::size_t gltfx_easing_kind_count() noexcept;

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
// the version (the easing API review of 05/12/2026). A consumer may rely on it.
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

// The progress of `easing` at `input`. Total: it never fails, never throws and never aborts. Three
// cases give NaN, in every build, Debug included: an input that is not finite; and a curve whose
// kind this build does not know (its number is not below gltfx_easing_kind_count()). Otherwise
// see the header comment for the ends and the outside of [0, 1].
[[nodiscard]] GLINTFX_API double gltfx_easing_progress(const gltfx_easing &easing,
                                                       double input) noexcept;

} // namespace glintfx
