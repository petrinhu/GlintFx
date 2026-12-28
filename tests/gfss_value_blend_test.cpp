// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstddef>
#include <expected>
#include <print>
#include <string_view>

#include "gfss/value_blend.hpp"
#include <glintfx/gfss/value.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_value_blend_test.cpp - ANIM-INTERPOLATE IN-2 (TODO.md, W9-B,
// GODS_LAWS.md GL-20/GL-22/GL-40). Two criteria, each written before its
// implementation:
//
//   I2  same nature, same unit: the points t = 0, 0.5 and 1 match values
//       worked out by hand in the rows below, and the ends are exact.
//   I3  different units (px against em, deg against rad, ...) are REFUSED
//       with a named error, never interpolated.
//
// Every expected number below is written here by hand from arithmetic,
// never copied from the implementation's output (GL-20). The row counts
// are printed and a zero count fails the run (GL-40).

namespace {

using glintfx::style::gltfx_gfss_angle_unit;
using glintfx::style::gltfx_gfss_length_unit;
using glintfx::style::gltfx_gfss_time_unit;
using glintfx::style::gltfx_gfss_value;
using glintfx::style::gltfx_gfss_value_kind;
using glintfx::style::detail::interpolate_scalar_value;
using glintfx::style::detail::value_blend_error;

gltfx_gfss_value number_of(double n) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::number;
    v.number = n;
    return v;
}

gltfx_gfss_value percentage_of(double p) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::percentage;
    v.percentage = p;
    return v;
}

gltfx_gfss_value length_of(double m, gltfx_gfss_length_unit u) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::length;
    v.length = {m, u};
    return v;
}

gltfx_gfss_value angle_of(double m, gltfx_gfss_angle_unit u) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::angle;
    v.angle = {m, u};
    return v;
}

gltfx_gfss_value time_of(double m, gltfx_gfss_time_unit u) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::time;
    v.duration = {m, u};
    return v;
}

gltfx_gfss_value keyword_of(std::string_view text) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::keyword;
    v.keyword_text = text;
    return v;
}

gltfx_gfss_value integer_of(long long n) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::integer;
    v.integer_value = n;
    return v;
}

// The magnitude the result carries, read field by field. Only the
// fields the row's own kind uses are read.
double magnitude_of(const gltfx_gfss_value &v) {
    switch (v.kind) {
    case gltfx_gfss_value_kind::number:
        return v.number;
    case gltfx_gfss_value_kind::percentage:
        return v.percentage;
    case gltfx_gfss_value_kind::length:
        return v.length.magnitude;
    case gltfx_gfss_value_kind::angle:
        return v.angle.magnitude;
    case gltfx_gfss_value_kind::time:
        return v.duration.magnitude;
    default:
        return std::nan("");
    }
}

// The unit name the result carries, through the library's own name
// tables. Empty for the unitless natures.
std::string_view unit_name_of(const gltfx_gfss_value &v) {
    switch (v.kind) {
    case gltfx_gfss_value_kind::length:
        return glintfx::style::gltfx_gfss_length_unit_name(v.length.unit);
    case gltfx_gfss_value_kind::angle:
        return glintfx::style::gltfx_gfss_angle_unit_name(v.angle.unit);
    case gltfx_gfss_value_kind::time:
        return glintfx::style::gltfx_gfss_time_unit_name(v.duration.unit);
    default:
        return {};
    }
}

struct scalar_row {
    gltfx_gfss_value from;
    gltfx_gfss_value to;
    double t = 0.0;
    double expected_magnitude = 0.0;
    std::string_view expected_unit;
    std::string_view paragraph;
};

struct refusal_row {
    gltfx_gfss_value from;
    gltfx_gfss_value to;
    value_blend_error expected_error = value_blend_error::not_scalar;
    std::string_view paragraph;
};

void check_scalar_row(const scalar_row &row) {
    const auto result = interpolate_scalar_value(row.from, row.to, row.t);
    GLINTFX_CHECK(result.has_value());
    if (!result.has_value()) {
        return;
    }
    GLINTFX_CHECK(result->kind == row.from.kind);
    GLINTFX_CHECK(unit_name_of(*result) == row.expected_unit);
    GLINTFX_CHECK(magnitude_of(*result) == row.expected_magnitude);
}

void check_refusal_row(const refusal_row &row) {
    const auto result = interpolate_scalar_value(row.from, row.to, 0.5);
    GLINTFX_CHECK(!result.has_value());
    if (result.has_value()) {
        return;
    }
    GLINTFX_CHECK(result.error() == row.expected_error);
}

} // namespace

// I2 - the three points on the same unit, worked out by hand. t = 0 must
// give exactly the start and t = 1 exactly the end; the 0.5 rows are
// the arithmetic mean of the two ends, by hand.
GLINTFX_TEST(gltfx_gfss_value_blend_same_unit_matches_hand_arithmetic) {
    const scalar_row rows[] = {
        {number_of(10.0), number_of(20.0), 0.0, 10.0, "", "number, t=0: the start"},
        {number_of(10.0), number_of(20.0), 0.5, 15.0, "", "number, t=0.5: (10+20)/2"},
        {number_of(10.0), number_of(20.0), 1.0, 20.0, "", "number, t=1: the end"},
        {percentage_of(0.0), percentage_of(100.0), 0.5, 50.0, "", "percentage, t=0.5: (0+100)/2"},
        {percentage_of(0.0), percentage_of(100.0), 1.0, 100.0, "", "percentage, t=1: the end"},
        {length_of(10.0, gltfx_gfss_length_unit::px), length_of(30.0, gltfx_gfss_length_unit::px),
         0.0, 10.0, "px", "length px, t=0: the start"},
        {length_of(10.0, gltfx_gfss_length_unit::px), length_of(30.0, gltfx_gfss_length_unit::px),
         0.5, 20.0, "px", "length px, t=0.5: (10+30)/2"},
        {length_of(10.0, gltfx_gfss_length_unit::px), length_of(30.0, gltfx_gfss_length_unit::px),
         1.0, 30.0, "px", "length px, t=1: the end"},
        {length_of(2.0, gltfx_gfss_length_unit::em), length_of(6.0, gltfx_gfss_length_unit::em),
         0.5, 4.0, "em", "length em, t=0.5: (2+6)/2"},
        {angle_of(0.0, gltfx_gfss_angle_unit::deg), angle_of(90.0, gltfx_gfss_angle_unit::deg), 0.5,
         45.0, "deg", "angle deg, t=0.5: (0+90)/2"},
        {angle_of(0.0, gltfx_gfss_angle_unit::deg), angle_of(90.0, gltfx_gfss_angle_unit::deg), 1.0,
         90.0, "deg", "angle deg, t=1: the end"},
        {time_of(2.0, gltfx_gfss_time_unit::s), time_of(4.0, gltfx_gfss_time_unit::s), 0.5, 3.0,
         "s", "time s, t=0.5: (2+4)/2"},
        {time_of(2.0, gltfx_gfss_time_unit::s), time_of(4.0, gltfx_gfss_time_unit::s), 1.0, 4.0,
         "s", "time s, t=1: the end"},
    };
    std::size_t counted = 0;
    for (const scalar_row &row : rows) {
        std::println("value_blend I2 row {}: {}", counted, row.paragraph);
        check_scalar_row(row);
        ++counted;
    }
    GLINTFX_CHECK(counted > 0);
}

// I2, extremes - the values the naive form a + t * (b - a) gets wrong.
// With a = 1e17 and b = 1 at t = 1 the naive expression gives 0; the
// exact answer is b. The same holds for a = -1e17 (naive gives 0 again).
GLINTFX_TEST(gltfx_gfss_value_blend_ends_are_exact_where_the_naive_form_is_not) {
    const scalar_row rows[] = {
        {number_of(1e17), number_of(1.0), 1.0, 1.0, "", "number 1e17 -> 1, t=1: exactly 1"},
        {number_of(1e17), number_of(1.0), 0.0, 1e17, "", "number 1e17 -> 1, t=0: exactly 1e17"},
        {number_of(-1e17), number_of(1.0), 1.0, 1.0, "", "number -1e17 -> 1, t=1: exactly 1"},
        {length_of(-1e17, gltfx_gfss_length_unit::px), length_of(1.0, gltfx_gfss_length_unit::px),
         1.0, 1.0, "px", "length -1e17px -> 1px, t=1: exactly 1px"},
        {length_of(-1e17, gltfx_gfss_length_unit::px), length_of(1.0, gltfx_gfss_length_unit::px),
         0.0, -1e17, "px", "length -1e17px -> 1px, t=0: exactly -1e17px"},
    };
    std::size_t counted = 0;
    for (const scalar_row &row : rows) {
        std::println("value_blend I2-extreme row {}: {}", counted, row.paragraph);
        check_scalar_row(row);
        ++counted;
    }
    GLINTFX_CHECK(counted > 0);
}

// I3 - different units or natures are refused with the named error. The
// refusal is the answer: an interpolated value is never produced.
GLINTFX_TEST(gltfx_gfss_value_blend_refuses_mixed_units_and_natures) {
    const refusal_row rows[] = {
        {length_of(10.0, gltfx_gfss_length_unit::px), length_of(2.0, gltfx_gfss_length_unit::em),
         value_blend_error::mixed_units, "px against em: refused"},
        {length_of(2.0, gltfx_gfss_length_unit::em), length_of(10.0, gltfx_gfss_length_unit::px),
         value_blend_error::mixed_units, "em against px, reversed order: refused"},
        {length_of(10.0, gltfx_gfss_length_unit::px), length_of(10.0, gltfx_gfss_length_unit::dp),
         value_blend_error::mixed_units, "px against dp, two screen units: refused"},
        {angle_of(0.0, gltfx_gfss_angle_unit::deg), angle_of(1.0, gltfx_gfss_angle_unit::rad),
         value_blend_error::mixed_units, "deg against rad: refused"},
        {time_of(1.0, gltfx_gfss_time_unit::s), time_of(1000.0, gltfx_gfss_time_unit::ms),
         value_blend_error::mixed_units, "s against ms, same dimension: refused"},
        {number_of(1.0), length_of(1.0, gltfx_gfss_length_unit::px),
         value_blend_error::mixed_natures, "number against length: refused"},
        {percentage_of(50.0), number_of(0.5), value_blend_error::mixed_natures,
         "percentage against number: refused"},
        {length_of(1.0, gltfx_gfss_length_unit::px), angle_of(1.0, gltfx_gfss_angle_unit::deg),
         value_blend_error::mixed_natures, "length against angle: refused"},
        {keyword_of("block"), number_of(1.0), value_blend_error::mixed_natures,
         "keyword against number: refused"},
        {keyword_of("block"), keyword_of("inline"), value_blend_error::not_scalar,
         "keyword against keyword: not a scalar, refused"},
        {integer_of(1), integer_of(2), value_blend_error::not_scalar,
         "integer against integer: not in this slice, refused"},
    };
    std::size_t counted = 0;
    for (const refusal_row &row : rows) {
        std::println("value_blend I3 row {}: {}", counted, row.paragraph);
        check_refusal_row(row);
        ++counted;
    }
    GLINTFX_CHECK(counted > 0);
}
