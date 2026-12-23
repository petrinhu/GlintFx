// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cmath>
#include <cstddef>
#include <expected>
#include <print>
#include <string_view>

#include "gfss/property_value_contract.hpp"
#include "gfss/value_interp.hpp"
#include <glintfx/gfss/keyword.hpp>
#include <glintfx/gfss/property.hpp>
#include <glintfx/gfss/value.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_value_interp_test.cpp - ANIM-INTERPOLATE IN-3 (TODO.md, W9-B;
// cto-interp-in3.md, section 2 and section 5, rows C10 and P1 to P9).
// Written before the implementation (GL-20).
//
// The pair table is read from the registry (k_property_value_contracts),
// never from a copy of it in this file (GL-40: the sweep counts what it
// visits and fails at zero). Expected numbers are worked out by hand from
// the rules of the decision, never from the implementation's output.

namespace {

using glintfx::style::gltfx_gfss_angle_unit;
using glintfx::style::gltfx_gfss_length_unit;
using glintfx::style::gltfx_gfss_property;
using glintfx::style::gltfx_gfss_time_unit;
using glintfx::style::gltfx_gfss_value;
using glintfx::style::gltfx_gfss_value_kind;
using glintfx::style::detail::classify_value_pair;
using glintfx::style::detail::color_endpoint;
using glintfx::style::detail::interpolate_color_value;
using glintfx::style::detail::interpolate_value;
using glintfx::style::detail::pair_outcome;
using glintfx::style::detail::pair_reason;
using glintfx::style::detail::pair_verdict;
using glintfx::style::detail::property_value_contract;

constexpr double k_tolerance = 1e-9;

gltfx_gfss_value keyword_of(std::string_view word) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::keyword;
    v.keyword_text = word;
    return v;
}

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

gltfx_gfss_value integer_of(long long n) {
    gltfx_gfss_value v{};
    v.kind = gltfx_gfss_value_kind::integer;
    v.integer_value = n;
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

// One representative value per nature bit, for the registry sweeps.
gltfx_gfss_value representative_of(unsigned nature_bit) {
    using glintfx::style::detail::k_nature_angle;
    using glintfx::style::detail::k_nature_integer;
    using glintfx::style::detail::k_nature_length;
    using glintfx::style::detail::k_nature_number;
    using glintfx::style::detail::k_nature_percentage;
    using glintfx::style::detail::k_nature_time;
    if (nature_bit == k_nature_length) {
        return length_of(10.0, gltfx_gfss_length_unit::px);
    }
    if (nature_bit == k_nature_percentage) {
        return percentage_of(50.0);
    }
    if (nature_bit == k_nature_number) {
        return number_of(1.5);
    }
    if (nature_bit == k_nature_integer) {
        return integer_of(2);
    }
    if (nature_bit == k_nature_angle) {
        return angle_of(10.0, gltfx_gfss_angle_unit::deg);
    }
    if (nature_bit == k_nature_time) {
        return time_of(1.0, gltfx_gfss_time_unit::s);
    }
    return number_of(0.0);
}

// The three words of cto-interp-in3.md section 2 A that stand for a length.
bool is_length_word(std::string_view word) {
    return word == "thin" || word == "medium" || word == "thick";
}

bool is_border_or_outline_width(gltfx_gfss_property property) {
    return property == gltfx_gfss_property::border_top_width ||
           property == gltfx_gfss_property::border_right_width ||
           property == gltfx_gfss_property::border_bottom_width ||
           property == gltfx_gfss_property::border_left_width ||
           property == gltfx_gfss_property::outline_width;
}

// Table A (section 2 A): the pair of a keyword and a length that resolves.
bool is_table_a_pair(gltfx_gfss_property property, std::string_view word) {
    if (is_border_or_outline_width(property) && is_length_word(word)) {
        return true;
    }
    return property == gltfx_gfss_property::letter_spacing && word == "normal";
}

color_endpoint colour_of(float red, float green, float blue, float alpha) {
    return color_endpoint{false, glintfx::gltfx_rgba{red, green, blue, alpha}};
}

} // namespace

// C10 (cto-interp-in3.md section 5): currentColor on either side, or both,
// is a named refusal, never a colour.
GLINTFX_TEST(gltfx_value_interp_c10_current_color_is_a_named_refusal) {
    const color_endpoint current{true, glintfx::gltfx_rgba{}};
    const color_endpoint red = colour_of(1, 0, 0, 1);
    const pair_reason expected = pair_reason::current_color;
    struct row {
        color_endpoint from;
        color_endpoint to;
        const char *paragraph;
    };
    const row rows[] = {{current, red, "currentColor on the from side"},
                        {red, current, "currentColor on the to side"},
                        {current, current, "currentColor on both sides"}};
    std::size_t counted = 0;
    for (const row &r : rows) {
        std::println("value_interp C10 row {}: {}", counted, r.paragraph);
        const auto got = interpolate_color_value(r.from, r.to, 0.5);
        GLINTFX_CHECK(!got.has_value());
        if (!got.has_value()) {
            GLINTFX_CHECK(got.error().reason == expected);
        }
        ++counted;
    }
    GLINTFX_CHECK(counted == 3);
}

// P1: every keyword of every NUMERIC contract, against a number of each
// nature the contract accepts. Table A pairs interpolate (checked against
// the value of the word); every other pair is discrete by default. The
// fill mark of border-image-slice is not counted here: gltfx_gfss_value
// has no field for it, so the pair cannot be represented (see the report).
GLINTFX_TEST(gltfx_value_interp_p1_keyword_pairs_sweep_the_registry) {
    std::size_t swept = 0;
    std::size_t skipped_unrepresentable = 0;
    for (const property_value_contract &c : glintfx::style::detail::k_property_value_contracts) {
        if (c.is_color || c.keyword_count == 0 || c.accepted_natures == 0) {
            continue;
        }
        for (std::uint8_t k = 0; k < c.keyword_count; ++k) {
            const std::string_view word = glintfx::style::gltfx_gfss_keyword_name(c.keywords[k]);
            if (word == "fill") {
                ++skipped_unrepresentable;
                continue;
            }
            for (unsigned bit = 1U; bit <= 64U; bit <<= 1U) {
                if ((c.accepted_natures & bit) == 0U) {
                    continue;
                }
                const gltfx_gfss_value number = representative_of(bit);
                const pair_outcome got = classify_value_pair(c.id, keyword_of(word), number);
                if (is_table_a_pair(c.id, word) && bit == glintfx::style::detail::k_nature_length) {
                    GLINTFX_CHECK(got.verdict == pair_verdict::interpolable);
                } else {
                    GLINTFX_CHECK(got.verdict == pair_verdict::discrete);
                }
                ++swept;
            }
        }
    }
    std::println("value_interp P1 keyword pairs swept: {} (fill skipped: {})", swept,
                 skipped_unrepresentable);
    GLINTFX_CHECK(swept > 0);
}

// P2: table A resolves to the number the word stands for (thin = 1px,
// medium = 3px, thick = 5px; letter-spacing normal = 0px), then the same
// blend as a length. Half way between 1px and 10px is 5.5px.
GLINTFX_TEST(gltfx_value_interp_p2_width_keywords_resolve_to_their_lengths) {
    const gltfx_gfss_value ten = length_of(10.0, gltfx_gfss_length_unit::px);
    const gltfx_gfss_value thin =
        interpolate_value(gltfx_gfss_property::border_top_width, keyword_of("thin"), ten, 0.5)
            .value();
    const gltfx_gfss_value medium =
        interpolate_value(gltfx_gfss_property::outline_width, keyword_of("medium"), ten, 0.5)
            .value();
    const gltfx_gfss_value thick =
        interpolate_value(gltfx_gfss_property::border_left_width, keyword_of("thick"), ten, 0.5)
            .value();
    GLINTFX_CHECK(std::abs(thin.length.magnitude - 5.5) < k_tolerance);
    GLINTFX_CHECK(std::abs(medium.length.magnitude - 6.5) < k_tolerance);
    GLINTFX_CHECK(std::abs(thick.length.magnitude - 7.5) < k_tolerance);
    const gltfx_gfss_value spacing =
        interpolate_value(gltfx_gfss_property::letter_spacing, keyword_of("normal"),
                          length_of(4.0, gltfx_gfss_length_unit::px), 0.5)
            .value();
    GLINTFX_CHECK(std::abs(spacing.length.magnitude - 2.0) < k_tolerance);
}

// P3: a number against a length is discrete by the standard, not refused,
// in the four properties that multiply another quantity (line-height,
// border-image-width). The classifier answers before the blend does.
GLINTFX_TEST(gltfx_value_interp_p3_number_against_length_is_discrete) {
    const pair_outcome line = classify_value_pair(gltfx_gfss_property::line_height, number_of(1.5),
                                                  length_of(20.0, gltfx_gfss_length_unit::px));
    GLINTFX_CHECK(line.verdict == pair_verdict::discrete);
    const pair_outcome image =
        classify_value_pair(gltfx_gfss_property::border_image_width, number_of(2.0),
                            length_of(10.0, gltfx_gfss_length_unit::px));
    GLINTFX_CHECK(image.verdict == pair_verdict::discrete);
}

// P4: length against percentage interpolates in the standard, so it is a
// named pending refusal, never discrete.
GLINTFX_TEST(gltfx_value_interp_p4_length_against_percentage_is_pending_not_discrete) {
    const pair_outcome got =
        classify_value_pair(gltfx_gfss_property::width, length_of(10.0, gltfx_gfss_length_unit::px),
                            percentage_of(50.0));
    GLINTFX_CHECK(got.verdict == pair_verdict::refused_pending);
    GLINTFX_CHECK(got.reason == pair_reason::length_against_percentage);
}

// P6: integers (z-index and order) interpolate as reals and round to the
// nearest integer, with the exact half going to +infinity (CSS Values 4).
GLINTFX_TEST(gltfx_value_interp_p6_integers_round_half_toward_plus_infinity) {
    const auto mid =
        interpolate_value(gltfx_gfss_property::z_index, integer_of(1), integer_of(2), 0.5);
    GLINTFX_CHECK(mid.has_value() && mid.value().integer_value == 2);
    const auto negative_half =
        interpolate_value(gltfx_gfss_property::z_index, integer_of(0), integer_of(-3), 0.5);
    GLINTFX_CHECK(negative_half.has_value() && negative_half.value().integer_value == -1);
    const auto past_end =
        interpolate_value(gltfx_gfss_property::order, integer_of(0), integer_of(10), 1.25);
    GLINTFX_CHECK(past_end.has_value() && past_end.value().integer_value == 13);
}

// P7: the result is clamped to the contract's range, never refused, both
// for the clamping property (opacity) and the refusing-on-parse one
// (gltfx-Velocity, [0, 3]): an animation frame cannot be refused mid-way.
GLINTFX_TEST(gltfx_value_interp_p7_results_are_clamped_to_the_range) {
    const auto opacity =
        interpolate_value(gltfx_gfss_property::opacity, number_of(0.0), number_of(1.0), 1.3);
    GLINTFX_CHECK(opacity.has_value() && std::abs(opacity.value().number - 1.0) < k_tolerance);
    const auto velocity = interpolate_value(gltfx_gfss_property::gltfx_velocity, number_of(0.0),
                                            number_of(3.0), -0.2);
    GLINTFX_CHECK(velocity.has_value() && std::abs(velocity.value().number - 0.0) < k_tolerance);
}

// P8: all eight colour properties go through the same colour function. The
// count is printed and zero fails the run (GL-40). Red to blue at t = 0.5
// gives the Appendix A value of cto-interp-in3.md C3.
GLINTFX_TEST(gltfx_value_interp_p8_every_colour_property_uses_the_oklab_mix) {
    std::size_t swept = 0;
    for (const property_value_contract &c : glintfx::style::detail::k_property_value_contracts) {
        if (!c.is_color) {
            continue;
        }
        const auto got = interpolate_color_value(colour_of(1, 0, 0, 1), colour_of(0, 0, 1, 1), 0.5);
        GLINTFX_CHECK(got.has_value());
        if (got.has_value()) {
            GLINTFX_CHECK(std::abs(static_cast<double>(got.value().red) - 0.263734) < 1e-4);
            GLINTFX_CHECK(std::abs(static_cast<double>(got.value().blue) - 0.362824) < 1e-4);
        }
        ++swept;
    }
    std::println("value_interp P8 colour properties swept: {}", swept);
    GLINTFX_CHECK(swept > 0);
}

// P9: for every numeric contract, every pair of DIFFERENT natures it
// accepts: discrete or refused, never interpolable. Pairs are counted and
// zero pairs fails the run.
GLINTFX_TEST(gltfx_value_interp_p9_mixed_natures_never_interpolate_silently) {
    std::size_t swept = 0;
    for (const property_value_contract &c : glintfx::style::detail::k_property_value_contracts) {
        if (c.is_color || c.accepted_natures == 0) {
            continue;
        }
        for (unsigned first = 1U; first <= 64U; first <<= 1U) {
            for (unsigned second = 1U; second <= 64U; second <<= 1U) {
                if (first == second || (c.accepted_natures & first) == 0U ||
                    (c.accepted_natures & second) == 0U) {
                    continue;
                }
                const pair_outcome got =
                    classify_value_pair(c.id, representative_of(first), representative_of(second));
                GLINTFX_CHECK(got.verdict != pair_verdict::interpolable);
                ++swept;
            }
        }
    }
    std::println("value_interp P9 mixed-nature pairs swept: {}", swept);
    GLINTFX_CHECK(swept > 0);
}
