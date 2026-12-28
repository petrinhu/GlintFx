// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <limits>
#include <string_view>
#include <utility>

#include <glintfx/core/easing.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

#include "core/easing_access.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// easing_test.cpp - ANIM-EASING (TODO.md; design in docs/reviews/auditoria-api-easing.md; GL-20
// TDD, GL-40 closed enumerations, GL-04 same behaviour on every system).
//
// EXPECTED VALUES. Every reference number here comes from an independent computation outside this
// library: the published Penner formulas (easings.net, src/easings/easingsFunctions.ts, read on
// 2026-12-19), rewritten in a Python script in double precision, never from the library's own
// output, or from arithmetic written by hand in the case itself. None is copied from a run of
// gltfx_easing_progress().
//
// TOLERANCES, both stated where they are used:
//   - kPennerTolerance (1e-12, absolute). Penner curves use sin, cos, pow and sqrt from the
//     system's math library, whose last bit can differ between libraries. 1e-12 is about 10^4 times
//     the last-bit error of a value of magnitude at most 2, so it absorbs that difference and still
//     catches any wrong coefficient (a changed coefficient moves a value by about 10^-3 or more).
//   - kBezierTolerance (1e-9, absolute). The bisection solves x(s) = input; near a point where x(s)
//     has a nearly zero slope, the error in s grows by 1 / x'(s), so the value of y carries a
//     larger error than a plain arithmetic step would. 1e-9 keeps a margin of about 10^3 over the
//     worst case measured for the degenerate curves cubic-bezier(0, 0, 0, 1) and (1, 0, 1, 1).
//
// EXACT AT THE ENDS (==), without tolerance: see every_curve_is_exact_at_both_ends_except_steps.

namespace {

using glintfx::gltfx_easing;
using glintfx::gltfx_easing_jump;
using glintfx::gltfx_easing_kind;
using glintfx::gltfx_easing_kind_count;
using glintfx::gltfx_err_code;

constexpr double kPennerTolerance = 1e-12;
constexpr double kBezierTolerance = 1e-9;
constexpr double kJumpTolerance = 1e-9;
constexpr double k_nan = std::numeric_limits<double>::quiet_NaN();
constexpr double k_inf = std::numeric_limits<double>::infinity();

// EVERY curve kind, once. The last enumerator must be the last entry: a new kind added to the enum
// and not to this array fails the check below (GL-40: the enumeration is closed).
constexpr std::array k_all_kinds = {
    gltfx_easing_kind::linear,          gltfx_easing_kind::css_ease,
    gltfx_easing_kind::css_ease_in,     gltfx_easing_kind::css_ease_out,
    gltfx_easing_kind::css_ease_in_out, gltfx_easing_kind::cubic_bezier,
    gltfx_easing_kind::steps,           gltfx_easing_kind::sine_in,
    gltfx_easing_kind::sine_out,        gltfx_easing_kind::sine_in_out,
    gltfx_easing_kind::quad_in,         gltfx_easing_kind::quad_out,
    gltfx_easing_kind::quad_in_out,     gltfx_easing_kind::cubic_in,
    gltfx_easing_kind::cubic_out,       gltfx_easing_kind::cubic_in_out,
    gltfx_easing_kind::quart_in,        gltfx_easing_kind::quart_out,
    gltfx_easing_kind::quart_in_out,    gltfx_easing_kind::quint_in,
    gltfx_easing_kind::quint_out,       gltfx_easing_kind::quint_in_out,
    gltfx_easing_kind::expo_in,         gltfx_easing_kind::expo_out,
    gltfx_easing_kind::expo_in_out,     gltfx_easing_kind::circ_in,
    gltfx_easing_kind::circ_out,        gltfx_easing_kind::circ_in_out,
    gltfx_easing_kind::back_in,         gltfx_easing_kind::back_out,
    gltfx_easing_kind::back_in_out,     gltfx_easing_kind::elastic_in,
    gltfx_easing_kind::elastic_out,     gltfx_easing_kind::elastic_in_out,
    gltfx_easing_kind::bounce_in,       gltfx_easing_kind::bounce_out,
    gltfx_easing_kind::bounce_in_out,
};

// The list is the WHOLE enumeration, in the enum's order: entry i has value i, and the list has as
// many entries as gltfx_easing_kind_count() reports at run time. A curve added to the enum breaks
// the count check (count_function_equals_the_number_of_listed_curves) until the list and the
// function are extended. count_listed_values below counts every value of the type.
constexpr bool kind_list_is_the_whole_enum() noexcept {
    for (std::size_t i = 0; i < k_all_kinds.size(); ++i) {
        if (static_cast<std::size_t>(std::to_underlying(k_all_kinds[i])) != i) {
            return false;
        }
    }
    return true;
}
static_assert(kind_list_is_the_whole_enum(),
              "k_all_kinds must list every gltfx_easing_kind, once, in the enum's order");

// Every enumerator, once, by a switch with NO default: a kind added to easing.hpp and not here is a
// -Wswitch warning, which the CI build (GLINTFX_WERROR=ON, -Wall) turns into an error. Every entry
// of k_all_kinds is checked against it below.
constexpr bool is_listed_kind(gltfx_easing_kind kind) noexcept {
    switch (kind) {
    case gltfx_easing_kind::linear:
    case gltfx_easing_kind::css_ease:
    case gltfx_easing_kind::css_ease_in:
    case gltfx_easing_kind::css_ease_out:
    case gltfx_easing_kind::css_ease_in_out:
    case gltfx_easing_kind::cubic_bezier:
    case gltfx_easing_kind::steps:
    case gltfx_easing_kind::sine_in:
    case gltfx_easing_kind::sine_out:
    case gltfx_easing_kind::sine_in_out:
    case gltfx_easing_kind::quad_in:
    case gltfx_easing_kind::quad_out:
    case gltfx_easing_kind::quad_in_out:
    case gltfx_easing_kind::cubic_in:
    case gltfx_easing_kind::cubic_out:
    case gltfx_easing_kind::cubic_in_out:
    case gltfx_easing_kind::quart_in:
    case gltfx_easing_kind::quart_out:
    case gltfx_easing_kind::quart_in_out:
    case gltfx_easing_kind::quint_in:
    case gltfx_easing_kind::quint_out:
    case gltfx_easing_kind::quint_in_out:
    case gltfx_easing_kind::expo_in:
    case gltfx_easing_kind::expo_out:
    case gltfx_easing_kind::expo_in_out:
    case gltfx_easing_kind::circ_in:
    case gltfx_easing_kind::circ_out:
    case gltfx_easing_kind::circ_in_out:
    case gltfx_easing_kind::back_in:
    case gltfx_easing_kind::back_out:
    case gltfx_easing_kind::back_in_out:
    case gltfx_easing_kind::elastic_in:
    case gltfx_easing_kind::elastic_out:
    case gltfx_easing_kind::elastic_in_out:
    case gltfx_easing_kind::bounce_in:
    case gltfx_easing_kind::bounce_out:
    case gltfx_easing_kind::bounce_in_out:
        return true;
    }
    return false;
}

constexpr bool every_listed_kind_is_known() noexcept {
    for (gltfx_easing_kind kind : k_all_kinds) {
        if (!is_listed_kind(kind)) {
            return false;
        }
    }
    return true;
}
static_assert(every_listed_kind_is_known(), "every k_all_kinds entry must be a known kind");

// Every value the type can hold, not only the enumerators: a curve appended AFTER the sentinel is a
// value that is_listed_kind answers true for, so this count moves and no longer equals the public
// count. The enum has a fixed underlying type, so every uint8_t value is a valid gltfx_easing_kind.
constexpr std::size_t count_listed_values() noexcept {
    std::size_t listed = 0;
    for (unsigned value = 0; value <= 0xFF; ++value) {
        if (is_listed_kind(static_cast<gltfx_easing_kind>(static_cast<std::uint8_t>(value)))) {
            ++listed;
        }
    }
    return listed;
}
// ANIM-EASING-KIND-COUNT (T-23, revisao-2312 A9): the sentinel `count` leaves the enum, the values
// are explicit numbers that never move, and the count is an exported function.
template <class E>
concept has_count_enumerator = requires { E::count; };
static_assert(!has_count_enumerator<gltfx_easing_kind>,
              "gltfx_easing_kind must not carry a `count` sentinel (T-23)");
static_assert(static_cast<std::uint8_t>(gltfx_easing_kind::linear) == 0,
              "the first curve is numbered 0");
static_assert(static_cast<std::uint8_t>(gltfx_easing_kind::bounce_in_out) == 36,
              "bounce_in_out keeps its explicit number 36 (curves are never renumbered)");

// The count is a function of the built library, so it is checked at run time, not in a
// static_assert.
GLINTFX_TEST(count_function_equals_the_number_of_listed_curves) {
    GLINTFX_CHECK(count_listed_values() == glintfx::gltfx_easing_kind_count());
    GLINTFX_CHECK(glintfx::gltfx_easing_kind_count() == std::size(k_all_kinds));
    GLINTFX_CHECK(kind_list_is_the_whole_enum());
    GLINTFX_CHECK(glintfx::gltfx_easing_kind_count() == 37);
}

// One named constructor, the kind it must build, and its progress at 0.25, 0.5 and 0.75
// (independent reference, see the header comment). The four CSS keywords are checked at the bezier
// tolerance.
struct named_row {
    gltfx_easing_kind kind;
    gltfx_easing (*make)() noexcept;
    double at_quarter;
    double at_half;
    double at_three_quarters;
};

// Not constexpr: the address of a function imported from the DLL is not a constant expression for
// clang.
const std::array k_named = {
    named_row{gltfx_easing_kind::linear, glintfx::gltfx_easing_linear, 0.25, 0.5, 0.75},
    named_row{gltfx_easing_kind::css_ease, glintfx::gltfx_easing_css_ease, 0.40851059135539587,
              0.80240338758485699, 0.96045897834897408},
    named_row{gltfx_easing_kind::css_ease_in, glintfx::gltfx_easing_css_ease_in,
              0.093464650718824863, 0.31535681257253931, 0.62186186917489021},
    named_row{gltfx_easing_kind::css_ease_out, glintfx::gltfx_easing_css_ease_out,
              0.37813813082510981, 0.68464318742746071, 0.90653534928117515},
    named_row{gltfx_easing_kind::css_ease_in_out, glintfx::gltfx_easing_css_ease_in_out,
              0.12916193104731982, 0.5, 0.87083806895268021},
    named_row{gltfx_easing_kind::sine_in, glintfx::gltfx_easing_sine_in, 0.076120467488713244,
              0.29289321881345248, 0.61731656763491023},
    named_row{gltfx_easing_kind::sine_out, glintfx::gltfx_easing_sine_out, 0.38268343236508977,
              0.70710678118654752, 0.92387953251128676},
    named_row{gltfx_easing_kind::sine_in_out, glintfx::gltfx_easing_sine_in_out,
              0.14644660940672624, 0.5, 0.85355339059327376},
    named_row{gltfx_easing_kind::quad_in, glintfx::gltfx_easing_quad_in, 0.0625, 0.25, 0.5625},
    named_row{gltfx_easing_kind::quad_out, glintfx::gltfx_easing_quad_out, 0.4375, 0.75, 0.9375},
    named_row{gltfx_easing_kind::quad_in_out, glintfx::gltfx_easing_quad_in_out, 0.125, 0.5, 0.875},
    named_row{gltfx_easing_kind::cubic_in, glintfx::gltfx_easing_cubic_in, 0.015625, 0.125,
              0.421875},
    named_row{gltfx_easing_kind::cubic_out, glintfx::gltfx_easing_cubic_out, 0.578125, 0.875,
              0.984375},
    named_row{gltfx_easing_kind::cubic_in_out, glintfx::gltfx_easing_cubic_in_out, 0.0625, 0.5,
              0.9375},
    named_row{gltfx_easing_kind::quart_in, glintfx::gltfx_easing_quart_in, 0.00390625, 0.0625,
              0.31640625},
    named_row{gltfx_easing_kind::quart_out, glintfx::gltfx_easing_quart_out, 0.68359375, 0.9375,
              0.99609375},
    named_row{gltfx_easing_kind::quart_in_out, glintfx::gltfx_easing_quart_in_out, 0.03125, 0.5,
              0.96875},
    named_row{gltfx_easing_kind::quint_in, glintfx::gltfx_easing_quint_in, 0.0009765625, 0.03125,
              0.2373046875},
    named_row{gltfx_easing_kind::quint_out, glintfx::gltfx_easing_quint_out, 0.7626953125, 0.96875,
              0.9990234375},
    named_row{gltfx_easing_kind::quint_in_out, glintfx::gltfx_easing_quint_in_out, 0.015625, 0.5,
              0.984375},
    named_row{gltfx_easing_kind::expo_in, glintfx::gltfx_easing_expo_in, 0.0055242717280199025,
              0.03125, 0.17677669529663688},
    named_row{gltfx_easing_kind::expo_out, glintfx::gltfx_easing_expo_out, 0.82322330470336312,
              0.96875, 0.9944757282719801},
    named_row{gltfx_easing_kind::expo_in_out, glintfx::gltfx_easing_expo_in_out, 0.015625, 0.5,
              0.984375},
    named_row{gltfx_easing_kind::circ_in, glintfx::gltfx_easing_circ_in, 0.031754163448145779,
              0.13397459621556135, 0.33856217223385235},
    named_row{gltfx_easing_kind::circ_out, glintfx::gltfx_easing_circ_out, 0.66143782776614765,
              0.86602540378443865, 0.96824583655185422},
    named_row{gltfx_easing_kind::circ_in_out, glintfx::gltfx_easing_circ_in_out,
              0.066987298107780677, 0.5, 0.93301270189221932},
    named_row{gltfx_easing_kind::back_in, glintfx::gltfx_easing_back_in, -0.06413656250000001,
              -0.08769750000000004, 0.18259031249999969},
    named_row{gltfx_easing_kind::back_out, glintfx::gltfx_easing_back_out, 0.8174096875000002,
              1.0876975, 1.0641365625},
    named_row{gltfx_easing_kind::back_in_out, glintfx::gltfx_easing_back_in_out, -0.09968184375,
              0.5, 1.09968184375},
    named_row{gltfx_easing_kind::elastic_in, glintfx::gltfx_easing_elastic_in,
              -0.005524271728019903, -0.015625000000000045, 0.08838834764831832},
    named_row{gltfx_easing_kind::elastic_out, glintfx::gltfx_easing_elastic_out, 0.9116116523516816,
              1.015625, 1.00552427172802},
    named_row{gltfx_easing_kind::elastic_in_out, glintfx::gltfx_easing_elastic_in_out,
              0.011969444423734044, 0.5, 0.988030555576266},
    named_row{gltfx_easing_kind::bounce_in, glintfx::gltfx_easing_bounce_in, 0.02734375, 0.234375,
              0.52734375},
    named_row{gltfx_easing_kind::bounce_out, glintfx::gltfx_easing_bounce_out, 0.47265625, 0.765625,
              0.97265625},
    named_row{gltfx_easing_kind::bounce_in_out, glintfx::gltfx_easing_bounce_in_out, 0.1171875, 0.5,
              0.8828125},
};

// The value of a kind for the cases that need one. cubic_bezier and steps take parameters, so they
// get fixed ones here; the named kinds come from their own constructor.
gltfx_easing value_of(gltfx_easing_kind kind) {
    if (kind == gltfx_easing_kind::cubic_bezier) {
        return glintfx::gltfx_easing_cubic_bezier(0.2, 0.3, 0.6, 0.5).value();
    }
    if (kind == gltfx_easing_kind::steps) {
        return glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_end).value();
    }
    for (const named_row &row : k_named) {
        if (row.kind == kind) {
            return row.make();
        }
    }
    return gltfx_easing{};
}

// The name of every kind. An exhaustive switch with NO default: a kind added to the enum and not
// listed here fails this file to compile under -Werror, before any runtime check runs (GL-40).
constexpr std::string_view kind_name(gltfx_easing_kind kind) {
    switch (kind) {
    case gltfx_easing_kind::linear:
        return "linear";
    case gltfx_easing_kind::css_ease:
        return "css_ease";
    case gltfx_easing_kind::css_ease_in:
        return "css_ease_in";
    case gltfx_easing_kind::css_ease_out:
        return "css_ease_out";
    case gltfx_easing_kind::css_ease_in_out:
        return "css_ease_in_out";
    case gltfx_easing_kind::cubic_bezier:
        return "cubic_bezier";
    case gltfx_easing_kind::steps:
        return "steps";
    case gltfx_easing_kind::sine_in:
        return "sine_in";
    case gltfx_easing_kind::sine_out:
        return "sine_out";
    case gltfx_easing_kind::sine_in_out:
        return "sine_in_out";
    case gltfx_easing_kind::quad_in:
        return "quad_in";
    case gltfx_easing_kind::quad_out:
        return "quad_out";
    case gltfx_easing_kind::quad_in_out:
        return "quad_in_out";
    case gltfx_easing_kind::cubic_in:
        return "cubic_in";
    case gltfx_easing_kind::cubic_out:
        return "cubic_out";
    case gltfx_easing_kind::cubic_in_out:
        return "cubic_in_out";
    case gltfx_easing_kind::quart_in:
        return "quart_in";
    case gltfx_easing_kind::quart_out:
        return "quart_out";
    case gltfx_easing_kind::quart_in_out:
        return "quart_in_out";
    case gltfx_easing_kind::quint_in:
        return "quint_in";
    case gltfx_easing_kind::quint_out:
        return "quint_out";
    case gltfx_easing_kind::quint_in_out:
        return "quint_in_out";
    case gltfx_easing_kind::expo_in:
        return "expo_in";
    case gltfx_easing_kind::expo_out:
        return "expo_out";
    case gltfx_easing_kind::expo_in_out:
        return "expo_in_out";
    case gltfx_easing_kind::circ_in:
        return "circ_in";
    case gltfx_easing_kind::circ_out:
        return "circ_out";
    case gltfx_easing_kind::circ_in_out:
        return "circ_in_out";
    case gltfx_easing_kind::back_in:
        return "back_in";
    case gltfx_easing_kind::back_out:
        return "back_out";
    case gltfx_easing_kind::back_in_out:
        return "back_in_out";
    case gltfx_easing_kind::elastic_in:
        return "elastic_in";
    case gltfx_easing_kind::elastic_out:
        return "elastic_out";
    case gltfx_easing_kind::elastic_in_out:
        return "elastic_in_out";
    case gltfx_easing_kind::bounce_in:
        return "bounce_in";
    case gltfx_easing_kind::bounce_out:
        return "bounce_out";
    case gltfx_easing_kind::bounce_in_out:
        return "bounce_in_out";
    }
    return "";
}

bool is_within(double got, double expected, double tolerance) {
    return std::fabs(got - expected) <= tolerance;
}

bool contains(gltfx_easing_kind kind) {
    for (gltfx_easing_kind listed : k_all_kinds) {
        if (listed == kind) {
            return true;
        }
    }
    return false;
}

} // namespace

// The four CSS keywords and the bezier ones use the bezier tolerance; the rest the Penner one.
static bool uses_bezier_tolerance(gltfx_easing_kind kind) {
    return kind == gltfx_easing_kind::css_ease || kind == gltfx_easing_kind::css_ease_in ||
           kind == gltfx_easing_kind::css_ease_out || kind == gltfx_easing_kind::css_ease_in_out ||
           kind == gltfx_easing_kind::cubic_bezier;
}

// The enumeration is closed (GL-40): it is walked, its count is printed from the array, and a
// count of zero is a failure, never a silent pass. Every named kind must also be in k_all_kinds.
GLINTFX_TEST(enumeration_covers_every_curve_once_and_ends_at_the_last_enumerator) {
    constexpr std::size_t count = std::size(k_all_kinds);
    std::printf("easing curves enumerated: %zu\n", count);
    GLINTFX_CHECK(count > 0);
    for (gltfx_easing_kind kind : k_all_kinds) {
        GLINTFX_CHECK(!kind_name(kind).empty());
    }
    GLINTFX_CHECK(k_all_kinds.back() == gltfx_easing_kind::bounce_in_out);
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t j = i + 1; j < count; ++j) {
            GLINTFX_CHECK(k_all_kinds[i] != k_all_kinds[j]);
        }
    }
    // Named kinds plus the two parameterised ones are the whole enumeration.
    GLINTFX_CHECK(std::size(k_named) + 2 == count);
    for (const named_row &row : k_named) {
        GLINTFX_CHECK(contains(row.kind));
    }
}

GLINTFX_TEST(every_named_constructor_builds_the_kind_it_names) {
    for (const named_row &row : k_named) {
        GLINTFX_CHECK(row.make().kind() == row.kind);
        GLINTFX_CHECK(row.make().steps() == 0);
    }
}

GLINTFX_TEST(every_curve_is_exact_at_both_ends_except_steps) {
    for (gltfx_easing_kind kind : k_all_kinds) {
        if (kind == gltfx_easing_kind::steps) {
            continue;
        }
        const gltfx_easing curve = value_of(kind);
        GLINTFX_CHECK(glintfx::gltfx_easing_progress(curve, 0.0) == 0.0);
        GLINTFX_CHECK(glintfx::gltfx_easing_progress(curve, 1.0) == 1.0);
    }
}

// The ends are part of the definition (the exact test above proves them with ==). Next to them the
// formulas give the end only up to a distance. kEndTolerance is 1e-7: the closest doubles to the
// ends, nextafter(0, 1) and nextafter(1, 0), are within 1e-7 of the end for every curve that is not
// declared below. circ-in has a vertical tangent at 1 and is 1 - 2^-26 (about 1.5e-8) away there.
// A slope error of 1e-6 is far outside this margin (the sabotage in the review adds exactly 1e-6).
constexpr double kEndTolerance = 1e-7;

// The declared jumps: the curves whose formula misses an end by a power of two (expo and elastic).
// The value next to that end must equal the reference, a power of two worked out by hand here.
namespace {
struct declared_jump {
    gltfx_easing_kind kind{};
    double end = 0.0;
    double reference = 0.0;
};
} // namespace

// The value the published formula gives at each end, from the reference script (independent of the
// C++): expo-in at 0 misses by 2^-10, expo in-out by 2^-11, the elastic in by 2^-11, and the
// elastic in-out (period 0.45) by about 8.5e-5. Each is a declared jump, not an end.
constexpr std::array k_declared_jumps = {
    declared_jump{gltfx_easing_kind::expo_in, 0.0, 0x1p-10},
    declared_jump{gltfx_easing_kind::expo_out, 1.0, 1.0 - 0x1p-10},
    declared_jump{gltfx_easing_kind::expo_in_out, 0.0, 0x1p-11},
    declared_jump{gltfx_easing_kind::expo_in_out, 1.0, 1.0 - 0x1p-11},
    declared_jump{gltfx_easing_kind::elastic_in, 0.0, -0x1p-11},
    declared_jump{gltfx_easing_kind::elastic_out, 1.0, 1.0 + 0x1p-11},
    declared_jump{gltfx_easing_kind::elastic_in_out, 0.0, 8.478914925143103e-05},
    declared_jump{gltfx_easing_kind::elastic_in_out, 1.0, 0.9999152108507485},
};

static const declared_jump *find_jump(gltfx_easing_kind kind, double end) {
    for (const declared_jump &jump : k_declared_jumps) {
        if (jump.kind == kind && jump.end == end) {
            return &jump;
        }
    }
    return nullptr;
}

// One end of one curve, at the input next to it: true when the value is where the claim says.
static bool end_holds(gltfx_easing_kind kind, const gltfx_easing &curve, double input, double end) {
    const double got = glintfx::gltfx_easing_progress(curve, input);
    const declared_jump *jump = find_jump(kind, end);
    if (jump != nullptr) {
        return is_within(got, jump->reference, kJumpTolerance);
    }
    return is_within(got, end, kEndTolerance);
}

static void print_end_failure(gltfx_easing_kind kind, double input, double end) {
    const gltfx_easing curve = value_of(kind);
    std::printf("%.*s next to end %g (input %.17g): got %.17g\n",
                static_cast<int>(kind_name(kind).size()), kind_name(kind).data(), end, input,
                glintfx::gltfx_easing_progress(curve, input));
}

// Every non-step curve, at both ends. The enumeration is walked and its count printed from the
// array; a count of zero is a failure, and each failing end is printed by the curve's name.
GLINTFX_TEST(every_curve_meets_its_ends_continuously_or_by_a_declared_jump) {
    const double next_to_zero = std::nextafter(0.0, 1.0);
    const double next_to_one = std::nextafter(1.0, 0.0);
    std::size_t count = 0;
    std::size_t failures = 0;
    for (gltfx_easing_kind kind : k_all_kinds) {
        if (kind == gltfx_easing_kind::steps) {
            continue;
        }
        ++count;
        const gltfx_easing curve = value_of(kind);
        if (!end_holds(kind, curve, next_to_zero, 0.0)) {
            print_end_failure(kind, next_to_zero, 0.0);
            ++failures;
        }
        if (!end_holds(kind, curve, next_to_one, 1.0)) {
            print_end_failure(kind, next_to_one, 1.0);
            ++failures;
        }
    }
    std::printf("curves checked at both ends: %zu, end failures: %zu\n", count, failures);
    GLINTFX_CHECK(count > 0);
    GLINTFX_CHECK(failures == 0);
}

GLINTFX_TEST(linear_is_the_identity_outside_and_inside_the_unit_interval) {
    const gltfx_easing linear = glintfx::gltfx_easing_linear();
    for (const double t : {0.1, 0.3, 0.7, -0.4, 1.6}) {
        GLINTFX_CHECK(glintfx::gltfx_easing_progress(linear, t) == t);
    }
}

GLINTFX_TEST(named_curves_match_their_reference_within_tolerance) {
    for (const named_row &row : k_named) {
        const double tolerance =
            uses_bezier_tolerance(row.kind) ? kBezierTolerance : kPennerTolerance;
        const gltfx_easing curve = row.make();
        GLINTFX_CHECK(
            is_within(glintfx::gltfx_easing_progress(curve, 0.25), row.at_quarter, tolerance));
        GLINTFX_CHECK(
            is_within(glintfx::gltfx_easing_progress(curve, 0.5), row.at_half, tolerance));
        GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(curve, 0.75), row.at_three_quarters,
                                tolerance));
    }
}

GLINTFX_TEST(penner_curves_match_reference_within_tolerance) {
    // Re-checked against the table above, one curve at a time, so a failing row names its curve.
    for (const named_row &row : k_named) {
        if (uses_bezier_tolerance(row.kind)) {
            continue;
        }
        const gltfx_easing curve = row.make();
        GLINTFX_CHECK(
            is_within(glintfx::gltfx_easing_progress(curve, 0.5), row.at_half, kPennerTolerance));
    }
}

GLINTFX_TEST(cubic_bezier_matches_reference_within_tolerance) {
    // The CSS ease, written by its control points: it must equal the named keyword.
    const gltfx_easing ease_points =
        glintfx::gltfx_easing_cubic_bezier(0.25, 0.1, 0.25, 1.0).value();
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(ease_points, 0.25), 0.40851059135539587,
                            kBezierTolerance));
    // Degenerate tangents: the slope of x(s) is nearly zero at both ends.
    const gltfx_easing left = glintfx::gltfx_easing_cubic_bezier(0.0, 0.0, 0.0, 1.0).value();
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(left, 0.25), 0.69055078897614961,
                            kBezierTolerance));
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(left, 0.5), 0.88988157484230975,
                            kBezierTolerance));
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(left, 0.75), 0.97644543667097001,
                            kBezierTolerance));
    const gltfx_easing right = glintfx::gltfx_easing_cubic_bezier(1.0, 0.0, 1.0, 1.0).value();
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(right, 0.25), 0.023554563329029987,
                            kBezierTolerance));
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(right, 0.5), 0.11011842515769025,
                            kBezierTolerance));
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(right, 0.75), 0.30944921102385039,
                            kBezierTolerance));
    // Overshoot: the maximum is above 1 and the end is still exact (checked above).
    const gltfx_easing overshoot =
        glintfx::gltfx_easing_cubic_bezier(0.34, 1.56, 0.64, 1.0).value();
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(overshoot, 0.25), 0.81628919869247175,
                            kBezierTolerance));
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(overshoot, 0.5), 1.0874006702186979,
                            kBezierTolerance));
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(overshoot, 0.75), 1.0596468599640332,
                            kBezierTolerance));
}

// The tangent rule of CSS Level 1, cubic-bezier() section 2.2.1, worked by hand for each branch.
GLINTFX_TEST(bezier_extends_by_the_tangent_outside_the_unit_interval) {
    // x1 = 0.2 > 0: below 0, the line through P0 and P1 has slope y1 / x1 = 1.5.
    // x2 = 0.6 < 1: above 1, the line through P2 and P3 has slope (1 - y2) / (1 - x2) = 1.25.
    const gltfx_easing general = glintfx::gltfx_easing_cubic_bezier(0.2, 0.3, 0.6, 0.5).value();
    GLINTFX_CHECK(
        is_within(glintfx::gltfx_easing_progress(general, -0.5), -0.75, kPennerTolerance));
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(general, 1.5), 1.625, kPennerTolerance));
    // x1 = 0 and x2 = 0: below 0 the output is the constant 0.
    const gltfx_easing flat_left = glintfx::gltfx_easing_cubic_bezier(0.0, 0.0, 0.0, 1.0).value();
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(flat_left, -0.5) == 0.0);
    // x2 = 0 with y2 = 1: above 1 the line through P2 and P3 is flat, so the output is 1.
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(flat_left, 1.5) == 1.0);
    // x1 = 1 and x2 = 1: above 1 the output is the constant 1; below 0 the slope is y1 / x1 = 0.
    const gltfx_easing flat_right = glintfx::gltfx_easing_cubic_bezier(1.0, 0.0, 1.0, 1.0).value();
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(flat_right, 1.5) == 1.0);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(flat_right, -0.5) == 0.0);
}

// steps(): positions and the jumps, each at the exact jump and one step on either side of it.
GLINTFX_TEST(steps_jump_at_its_positions_and_holds_between_them) {
    const gltfx_easing jump_start =
        glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_start).value();
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_start, 0.0) == 0.25);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_start, 0.2499) == 0.25);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_start, 0.25) == 0.5);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_start, 0.5) == 0.75);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_start, 1.0) == 1.0);

    const gltfx_easing jump_end =
        glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_end).value();
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_end, 0.0) == 0.0);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_end, 0.2499) == 0.0);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_end, 0.25) == 0.25);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_end, 0.75) == 0.75);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_end, 1.0) == 1.0);

    // jump-none with 4 steps has 3 jumps: 0, 1/3, 2/3, 1.
    const gltfx_easing jump_none =
        glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_none).value();
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(jump_none, 0.0), 0.0, kPennerTolerance));
    GLINTFX_CHECK(
        is_within(glintfx::gltfx_easing_progress(jump_none, 0.25), 1.0 / 3.0, kPennerTolerance));
    GLINTFX_CHECK(
        is_within(glintfx::gltfx_easing_progress(jump_none, 0.5), 2.0 / 3.0, kPennerTolerance));
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_none, 0.75) == 1.0);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_none, 1.0) == 1.0);

    // jump-both with 4 steps has 5 jumps: 1/5 at 0 and 1 at 1.
    const gltfx_easing jump_both =
        glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_both).value();
    GLINTFX_CHECK(is_within(glintfx::gltfx_easing_progress(jump_both, 0.0), 0.2, kPennerTolerance));
    GLINTFX_CHECK(
        is_within(glintfx::gltfx_easing_progress(jump_both, 0.25), 0.4, kPennerTolerance));
    GLINTFX_CHECK(
        is_within(glintfx::gltfx_easing_progress(jump_both, 0.75), 0.8, kPennerTolerance));
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_both, 1.0) == 1.0);

    // jump-none with 2 steps: one jump, at one half.
    const gltfx_easing none_two =
        glintfx::gltfx_easing_steps(2, gltfx_easing_jump::jump_none).value();
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(none_two, 0.49) == 0.0);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(none_two, 0.5) == 1.0);
}

// Outside [0, 1] steps() follows CSS Level 1 literally (section 2.3.1, steps 4 and 6): a negative
// input is not clamped to zero, and a step above the last jump is clamped only while the input is
// <= 1, so above 1 the output can exceed 1. See docs/reviews/auditoria-api-easing.md, open point 1.
GLINTFX_TEST(steps_outside_the_unit_interval_follows_the_css_algorithm) {
    const gltfx_easing jump_end =
        glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_end).value();
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_end, -0.1) == -0.25);
    GLINTFX_CHECK(glintfx::gltfx_easing_progress(jump_end, 1.5) == 1.5);
}

GLINTFX_TEST(steps_keeps_its_parameters) {
    const gltfx_easing curve = glintfx::gltfx_easing_steps(7, gltfx_easing_jump::jump_both).value();
    GLINTFX_CHECK(curve.kind() == gltfx_easing_kind::steps);
    GLINTFX_CHECK(curve.steps() == 7);
    GLINTFX_CHECK(curve.jump() == gltfx_easing_jump::jump_both);
}

GLINTFX_TEST(steps_refuses_zero_steps_and_one_jump_none_by_the_name_steps) {
    const auto zero = glintfx::gltfx_easing_steps(0, gltfx_easing_jump::jump_end);
    GLINTFX_CHECK(zero.has_error());
    GLINTFX_CHECK(zero.err().code() == gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(zero.err().rejected_value() == "steps");

    const auto one_none = glintfx::gltfx_easing_steps(1, gltfx_easing_jump::jump_none);
    GLINTFX_CHECK(one_none.has_error());
    GLINTFX_CHECK(one_none.err().rejected_value() == "steps");

    // One step is fine for the three jumps that have a jump at the start or at the end.
    GLINTFX_CHECK(glintfx::gltfx_easing_steps(1, gltfx_easing_jump::jump_start).has_value());
}

GLINTFX_TEST(steps_refuses_a_jump_this_build_does_not_know_by_the_name_jump) {
    // The out-of-range cast below is the point of this case: a jump value that no enumerator holds,
    // the one steps() must refuse by name.
    // The cast is deliberate: 9 is not an enumerator, and steps() must refuse it.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: deliberate
    const auto unknown = glintfx::gltfx_easing_steps(4, static_cast<gltfx_easing_jump>(9));
    GLINTFX_CHECK(unknown.has_error());
    GLINTFX_CHECK(unknown.err().code() == gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(unknown.err().rejected_value() == "jump");
}

GLINTFX_TEST(cubic_bezier_refuses_each_out_of_range_or_non_finite_field_by_its_name) {
    const auto x1_high = glintfx::gltfx_easing_cubic_bezier(1.5, 0.0, 0.5, 0.5);
    GLINTFX_CHECK(x1_high.has_error());
    GLINTFX_CHECK(x1_high.err().code() == gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(x1_high.err().rejected_value() == "x1");

    const auto x2_low = glintfx::gltfx_easing_cubic_bezier(0.5, 0.0, -0.1, 0.5);
    GLINTFX_CHECK(x2_low.has_error());
    GLINTFX_CHECK(x2_low.err().rejected_value() == "x2");

    const auto x1_nan = glintfx::gltfx_easing_cubic_bezier(k_nan, 0.0, 0.5, 0.5);
    GLINTFX_CHECK(x1_nan.err().rejected_value() == "x1");

    const auto y1_nan = glintfx::gltfx_easing_cubic_bezier(0.1, k_nan, 0.5, 0.5);
    GLINTFX_CHECK(y1_nan.has_error());
    GLINTFX_CHECK(y1_nan.err().rejected_value() == "y1");

    const auto y2_inf = glintfx::gltfx_easing_cubic_bezier(0.1, 0.0, 0.5, k_inf);
    GLINTFX_CHECK(y2_inf.has_error());
    GLINTFX_CHECK(y2_inf.err().rejected_value() == "y2");

    const auto x2_nan = glintfx::gltfx_easing_cubic_bezier(0.1, 0.0, k_nan, 0.5);
    GLINTFX_CHECK(x2_nan.err().rejected_value() == "x2");
}

// y is free (CSS): a y outside [0, 1] is accepted, and is the overshoot of the curve.
GLINTFX_TEST(cubic_bezier_accepts_y_outside_the_unit_interval) {
    GLINTFX_CHECK(glintfx::gltfx_easing_cubic_bezier(0.1, -1.0, 0.5, 2.0).has_value());
}

GLINTFX_TEST(non_finite_input_gives_nan_for_every_curve) {
    for (gltfx_easing_kind kind : k_all_kinds) {
        const gltfx_easing curve = value_of(kind);
        GLINTFX_CHECK(std::isnan(glintfx::gltfx_easing_progress(curve, k_nan)));
        GLINTFX_CHECK(std::isnan(glintfx::gltfx_easing_progress(curve, k_inf)));
        GLINTFX_CHECK(std::isnan(glintfx::gltfx_easing_progress(curve, -k_inf)));
    }
}

// R4 (docs/api-conventions.md): a kind this build does not know, read from a newer version's value,
// gives NaN at every input, the ends included, and never aborts. The value is built through the
// internal door, with the number the count reports: the first number past the last known curve.
GLINTFX_TEST(unknown_kind_gives_nan_at_every_input_in_every_build) {
    const auto unknown = static_cast<gltfx_easing_kind>(gltfx_easing_kind_count());
    const gltfx_easing curve = glintfx::easing_access::make_fixed(unknown, {});
    // The interior first: it goes through the dispatch, which must not abort in a debug build.
    GLINTFX_CHECK(std::isnan(glintfx::gltfx_easing_progress(curve, 0.5)));
    GLINTFX_CHECK(std::isnan(glintfx::gltfx_easing_progress(curve, k_nan)));
    GLINTFX_CHECK(std::isnan(glintfx::gltfx_easing_progress(curve, 0.0)));
    GLINTFX_CHECK(std::isnan(glintfx::gltfx_easing_progress(curve, 1.0)));
}

// The Penner curves: every kind that is neither a named CSS curve nor cubic-bezier() nor steps().
static bool is_penner(gltfx_easing_kind kind) {
    switch (kind) {
    case gltfx_easing_kind::linear:
    case gltfx_easing_kind::css_ease:
    case gltfx_easing_kind::css_ease_in:
    case gltfx_easing_kind::css_ease_out:
    case gltfx_easing_kind::css_ease_in_out:
    case gltfx_easing_kind::cubic_bezier:
    case gltfx_easing_kind::steps:
        return false;
    case gltfx_easing_kind::sine_in:
    case gltfx_easing_kind::sine_out:
    case gltfx_easing_kind::sine_in_out:
    case gltfx_easing_kind::quad_in:
    case gltfx_easing_kind::quad_out:
    case gltfx_easing_kind::quad_in_out:
    case gltfx_easing_kind::cubic_in:
    case gltfx_easing_kind::cubic_out:
    case gltfx_easing_kind::cubic_in_out:
    case gltfx_easing_kind::quart_in:
    case gltfx_easing_kind::quart_out:
    case gltfx_easing_kind::quart_in_out:
    case gltfx_easing_kind::quint_in:
    case gltfx_easing_kind::quint_out:
    case gltfx_easing_kind::quint_in_out:
    case gltfx_easing_kind::expo_in:
    case gltfx_easing_kind::expo_out:
    case gltfx_easing_kind::expo_in_out:
    case gltfx_easing_kind::circ_in:
    case gltfx_easing_kind::circ_out:
    case gltfx_easing_kind::circ_in_out:
    case gltfx_easing_kind::back_in:
    case gltfx_easing_kind::back_out:
    case gltfx_easing_kind::back_in_out:
    case gltfx_easing_kind::elastic_in:
    case gltfx_easing_kind::elastic_out:
    case gltfx_easing_kind::elastic_in_out:
    case gltfx_easing_kind::bounce_in:
    case gltfx_easing_kind::bounce_out:
    case gltfx_easing_kind::bounce_in_out:
        return true;
    }
    return false;
}

// The Penner curves are not defined outside [0, 1]: their formulas are not CSS, so the ends are
// held. A finite input below 0 gives exactly 0 and above 1 exactly 1, compared with ==.
GLINTFX_TEST(penner_curves_hold_their_ends_outside_the_unit_interval) {
    const std::array outside = {-1e6, -0.5, std::nextafter(0.0, -1.0), std::nextafter(1.0, 2.0),
                                1.5,  1e6};
    std::size_t count = 0;
    for (gltfx_easing_kind kind : k_all_kinds) {
        if (!is_penner(kind)) {
            continue;
        }
        ++count;
        const gltfx_easing curve = value_of(kind);
        for (const double input : outside) {
            const double expected = input < 0.0 ? 0.0 : 1.0;
            const double got = glintfx::gltfx_easing_progress(curve, input);
            if (got != expected) {
                std::printf("%.*s at %.17g: got %.17g, expected %.17g\n",
                            static_cast<int>(kind_name(kind).size()), kind_name(kind).data(), input,
                            got, expected);
            }
            GLINTFX_CHECK(got == expected);
        }
    }
    std::printf("penner curves held at their ends outside [0, 1]: %zu\n", count);
    GLINTFX_CHECK(count > 0);
}

GLINTFX_TEST(equal_parameters_compare_equal_and_different_curves_do_not) {
    GLINTFX_CHECK(glintfx::gltfx_easing_css_ease() == glintfx::gltfx_easing_css_ease());
    GLINTFX_CHECK(glintfx::gltfx_easing_css_ease() != glintfx::gltfx_easing_css_ease_in());
    GLINTFX_CHECK(gltfx_easing{} == glintfx::gltfx_easing_linear());
    const gltfx_easing a = glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_end).value();
    const gltfx_easing b = glintfx::gltfx_easing_steps(4, gltfx_easing_jump::jump_start).value();
    GLINTFX_CHECK(a != b);
}

// The progress function is total: it is declared noexcept, and it is the one call a consumer
// makes per frame, so it is checked at compile time as well.
static_assert(noexcept(glintfx::gltfx_easing_progress(gltfx_easing{}, 0.0)));
