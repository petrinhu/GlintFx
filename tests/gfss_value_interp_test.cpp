// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <print>
#include <string_view>
#include <vector>

#include "gfss/declaration_list_parse.hpp"
#include "gfss/interpolation_class.hpp"
#include "gfss/property_value_contract.hpp"
#include "gfss/value_interp.hpp"
#include "gfss/value_list_interp.hpp"
#include <glintfx/gfss/keyword.hpp>
#include <glintfx/gfss/property.hpp>
#include <glintfx/gfss/value.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_value_interp_test.cpp - ANIM-INTERPOLATE IN-3 (TODO.md, W9-B;
// cto-interp-in3.md, sections 2, 5 and 8). Written before the implementation
// (GL-20). Round 1 correction: P1 and P8 rewritten, P5 added (section 8.3).
//
// The sweeps read the registry (k_property_value_contracts), never a copy of
// it. The pair table of P1 and the colour list of P8 are transcribed here from
// the decision, so a registry row without a line here fails, and a line here
// without a registry row fails too. Expected numbers are worked out by hand.

namespace {

using glintfx::style::gltfx_gfss_angle_unit;
using glintfx::style::gltfx_gfss_cursor;
using glintfx::style::gltfx_gfss_length_unit;
using glintfx::style::gltfx_gfss_property;
using glintfx::style::gltfx_gfss_time_unit;
using glintfx::style::gltfx_gfss_value;
using glintfx::style::gltfx_gfss_value_kind;
using glintfx::style::detail::classify_value_pair;
using glintfx::style::detail::color_endpoint;
using glintfx::style::detail::gfss_declaration_value_form;
using glintfx::style::detail::interpolate_color_property;
using glintfx::style::detail::interpolate_color_value;
using glintfx::style::detail::interpolate_value;
using glintfx::style::detail::interpolate_value_list;
using glintfx::style::detail::interpolation_class;
using glintfx::style::detail::interpolation_class_of;
using glintfx::style::detail::pair_outcome;
using glintfx::style::detail::pair_reason;
using glintfx::style::detail::pair_verdict;
using glintfx::style::detail::parse_declaration_list;
using glintfx::style::detail::property_value_contract;
using glintfx::style::detail::value_list_result;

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

color_endpoint colour_of(float red, float green, float blue, float alpha) {
    return color_endpoint{false, glintfx::gltfx_rgba{red, green, blue, alpha}};
}

// The row classes of cto-interp-in3.md section 2: A resolves to a length,
// B is discrete by the standard, C is the border-image-slice mark.
enum class row_class : std::uint8_t {
    length_value,
    discrete,
    marked,
};

struct table_row {
    gltfx_gfss_property property{};
    std::string_view word;
    row_class cls{};
};

using pair_table = std::array<table_row, 38>;
using P = gltfx_gfss_property;
using R = row_class;

// The 38 (property, keyword) pairs of the numeric contracts of the registry,
// transcribed from section 2 (A, B and C) and fact 4 of section 0. Data, not
// code: a namespace-scope constant, so no function holds the whole table.
constexpr pair_table k_pair_rows{{
    {P::border_top_width, "thin", R::length_value},
    {P::border_top_width, "medium", R::length_value},
    {P::border_top_width, "thick", R::length_value},
    {P::border_right_width, "thin", R::length_value},
    {P::border_right_width, "medium", R::length_value},
    {P::border_right_width, "thick", R::length_value},
    {P::border_bottom_width, "thin", R::length_value},
    {P::border_bottom_width, "medium", R::length_value},
    {P::border_bottom_width, "thick", R::length_value},
    {P::border_left_width, "thin", R::length_value},
    {P::border_left_width, "medium", R::length_value},
    {P::border_left_width, "thick", R::length_value},
    {P::outline_width, "thin", R::length_value},
    {P::outline_width, "medium", R::length_value},
    {P::outline_width, "thick", R::length_value},
    {P::letter_spacing, "normal", R::length_value},
    {P::width, "auto", R::discrete},
    {P::height, "auto", R::discrete},
    {P::min_width, "auto", R::discrete},
    {P::min_height, "auto", R::discrete},
    {P::max_width, "none", R::discrete},
    {P::max_height, "none", R::discrete},
    {P::margin_top, "auto", R::discrete},
    {P::margin_right, "auto", R::discrete},
    {P::margin_bottom, "auto", R::discrete},
    {P::margin_left, "auto", R::discrete},
    {P::top, "auto", R::discrete},
    {P::right, "auto", R::discrete},
    {P::bottom, "auto", R::discrete},
    {P::left, "auto", R::discrete},
    {P::z_index, "auto", R::discrete},
    {P::flex_basis, "auto", R::discrete},
    {P::background_size, "auto", R::discrete},
    {P::background_size, "contain", R::discrete},
    {P::background_size, "cover", R::discrete},
    {P::border_image_width, "auto", R::discrete},
    {P::line_height, "normal", R::discrete},
    {P::border_image_slice, "fill", R::marked},
}};

// Index of the row for (property, word), or the table size when the registry
// pair has no row.
std::size_t find_row(gltfx_gfss_property property, std::string_view word) {
    for (std::size_t i = 0; i < k_pair_rows.size(); ++i) {
        if (k_pair_rows[i].property == property && k_pair_rows[i].word == word) {
            return i;
        }
    }
    return k_pair_rows.size();
}

using visit_flags = std::array<bool, 38>;

struct sweep_tally {
    std::size_t pairs = 0;
    std::size_t comparisons = 0;
    std::size_t unmatched = 0;
};

// One (keyword, nature) comparison. The expectation is written from the row
// class, never from the classifier's output.
void check_pair_against_row(const table_row &row, const gltfx_gfss_value &keyword, unsigned bit,
                            sweep_tally &tally) {
    using glintfx::style::detail::k_nature_length;
    const pair_outcome got = classify_value_pair(row.property, keyword, representative_of(bit));
    ++tally.comparisons;
    if (row.cls == row_class::marked) {
        GLINTFX_CHECK(got.verdict == pair_verdict::refused_pending);
        GLINTFX_CHECK(got.reason == pair_reason::needs_value_list);
        return;
    }
    const bool interpolates = row.cls == row_class::length_value && bit == k_nature_length;
    GLINTFX_CHECK(got.verdict ==
                  (interpolates ? pair_verdict::interpolable : pair_verdict::discrete));
}

void sweep_contract(const property_value_contract &c, visit_flags &visited, sweep_tally &tally) {
    for (std::uint8_t k = 0; k < c.keyword_count; ++k) {
        const std::string_view word = glintfx::style::gltfx_gfss_keyword_name(c.keywords[k]);
        const std::size_t index = find_row(c.id, word);
        if (index == k_pair_rows.size()) {
            ++tally.unmatched;
            continue;
        }
        visited[index] = true;
        ++tally.pairs;
        for (unsigned bit = 1U; bit <= 64U; bit <<= 1U) {
            if ((c.accepted_natures & bit) != 0U) {
                check_pair_against_row(k_pair_rows[index], keyword_of(word), bit, tally);
            }
        }
    }
}

std::size_t count_unvisited(const visit_flags &visited) {
    std::size_t unvisited = 0;
    for (const bool seen : visited) {
        if (!seen) {
            ++unvisited;
        }
    }
    return unvisited;
}

template <class T>
bool refused_with(const std::expected<T, pair_outcome> &got, pair_verdict verdict,
                  pair_reason reason) {
    return !got.has_value() && got.error().verdict == verdict && got.error().reason == reason;
}

// The fill mark is the last value of a result, and the four sides carry `want`.
void check_four_sides_with_mark(const std::expected<value_list_result, pair_outcome> &got,
                                double want) {
    GLINTFX_CHECK(got.has_value());
    if (!got.has_value()) {
        return;
    }
    const value_list_result &list = got.value();
    GLINTFX_CHECK(list.count == 5);
    for (std::size_t side = 0; side < 4 && side < list.count; ++side) {
        GLINTFX_CHECK(std::abs(list.values[side].number - want) < k_tolerance);
    }
    GLINTFX_CHECK(list.values[4].kind == gltfx_gfss_value_kind::keyword);
    GLINTFX_CHECK(list.values[4].keyword_text == "fill");
}

// The colour properties of the registry, by sheet name (registry section 6,
// the `cor` rows: 8 of them).
constexpr std::array<std::string_view, 8> k_colour_sheet_names{{
    "color",
    "border-top-color",
    "border-right-color",
    "border-bottom-color",
    "border-left-color",
    "background-color",
    "outline-color",
    "gltfx-Text_Outline_Color",
}};

std::size_t colour_name_index(std::string_view name) {
    for (std::size_t i = 0; i < k_colour_sheet_names.size(); ++i) {
        if (k_colour_sheet_names[i] == name) {
            return i;
        }
    }
    return k_colour_sheet_names.size();
}

void check_red_to_blue_midpoint(const std::expected<glintfx::gltfx_rgba, pair_outcome> &got) {
    GLINTFX_CHECK(got.has_value());
    if (got.has_value()) {
        GLINTFX_CHECK(std::abs(static_cast<double>(got.value().red) - 0.263734) < 1e-4);
        GLINTFX_CHECK(std::abs(static_cast<double>(got.value().blue) - 0.362824) < 1e-4);
    }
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
        const char *paragraph = nullptr;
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

// P1: the 38 (property, keyword) pairs of the numeric contracts, read from the
// registry, each checked against a number of every nature the contract
// accepts. The pair count is printed and must be exactly 38; a registry pair
// without a table row, or a table row the registry never visits, fails.
GLINTFX_TEST(gltfx_value_interp_p1_keyword_pairs_sweep_the_registry) {
    visit_flags visited{};
    sweep_tally tally;
    for (const property_value_contract &c : glintfx::style::detail::k_property_value_contracts) {
        if (interpolation_class_of(c.id) == interpolation_class::interpolable_number) {
            sweep_contract(c, visited, tally);
        }
    }
    const std::size_t unvisited = count_unvisited(visited);
    std::println("value_interp P1 pairs: {}, comparisons: {}, unmatched: {}, unvisited rows: {}",
                 tally.pairs, tally.comparisons, tally.unmatched, unvisited);
    GLINTFX_CHECK(tally.pairs == 38);
    GLINTFX_CHECK(tally.unmatched == 0);
    GLINTFX_CHECK(unvisited == 0);
    GLINTFX_CHECK(tally.comparisons > 0);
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

// P5a: the fill mark of border-image-slice is a list marker, not a value. It
// is taken out of each side wherever it stands, and the four sides interpolate
// with it kept last. A mark on one side only is discrete.
GLINTFX_TEST(gltfx_value_interp_p5_slice_mark_is_a_list_marker) {
    const auto slice = gltfx_gfss_property::border_image_slice;
    const std::vector<gltfx_gfss_value> ten_fill{number_of(10.0), keyword_of("fill")};
    const std::vector<gltfx_gfss_value> fill_ten{keyword_of("fill"), number_of(10.0)};
    const std::vector<gltfx_gfss_value> twenty_fill{number_of(20.0), keyword_of("fill")};
    const std::vector<gltfx_gfss_value> twenty{number_of(20.0)};
    check_four_sides_with_mark(interpolate_value_list(slice, ten_fill, twenty_fill, 0.5), 15.0);
    check_four_sides_with_mark(interpolate_value_list(slice, fill_ten, twenty_fill, 0.5), 15.0);
    const auto one_side = interpolate_value_list(slice, ten_fill, twenty, 0.5);
    GLINTFX_CHECK(refused_with(one_side, pair_verdict::discrete, pair_reason::none));
    const auto other_side = interpolate_value_list(slice, twenty, ten_fill, 0.5);
    GLINTFX_CHECK(refused_with(other_side, pair_verdict::discrete, pair_reason::none));
}

// P5b: a second mark is not silent. It stays a component, and the component
// classifier refuses it (needs_value_list). Five plain numbers are outside the
// 1 to 4 arity, and the mark does not count towards the four.
GLINTFX_TEST(gltfx_value_interp_p5_second_mark_and_arity_are_named_refusals) {
    const auto slice = gltfx_gfss_property::border_image_slice;
    const std::vector<gltfx_gfss_value> ten_fill_fill{number_of(10.0), keyword_of("fill"),
                                                      keyword_of("fill")};
    const std::vector<gltfx_gfss_value> twenty_fill{number_of(20.0), keyword_of("fill")};
    GLINTFX_CHECK(refused_with(interpolate_value_list(slice, ten_fill_fill, twenty_fill, 0.5),
                               pair_verdict::refused_pending, pair_reason::needs_value_list));
    const std::vector<gltfx_gfss_value> four_and_mark{
        number_of(10.0), number_of(20.0), number_of(30.0), number_of(40.0), keyword_of("fill")};
    const auto four = interpolate_value_list(slice, four_and_mark, four_and_mark, 0.5);
    GLINTFX_CHECK(four.has_value());
    if (four.has_value()) {
        GLINTFX_CHECK(four.value().count == 5);
        GLINTFX_CHECK(std::abs(four.value().values[0].number - 10.0) < k_tolerance);
        GLINTFX_CHECK(std::abs(four.value().values[3].number - 40.0) < k_tolerance);
    }
    const std::vector<gltfx_gfss_value> five{number_of(10.0), number_of(20.0), number_of(30.0),
                                             number_of(40.0), number_of(50.0)};
    GLINTFX_CHECK(refused_with(interpolate_value_list(slice, five, five, 0.5),
                               pair_verdict::refused_pending, pair_reason::outside_arity));
    const std::vector<gltfx_gfss_value> only_mark{keyword_of("fill")};
    GLINTFX_CHECK(refused_with(interpolate_value_list(slice, only_mark, only_mark, 0.5),
                               pair_verdict::refused_pending, pair_reason::outside_arity));
}

// P5c: the four sides follow the CSS distribution (one value: all four; two:
// top/bottom then right/left; and so on). [10] against [20 30] at t = 0.5
// gives (15, 20, 15, 20): top 15, right 20, bottom 15, left 20.
GLINTFX_TEST(gltfx_value_interp_p5_four_sides_follow_the_css_distribution) {
    const auto slice = gltfx_gfss_property::border_image_slice;
    const std::vector<gltfx_gfss_value> one{number_of(10.0)};
    const std::vector<gltfx_gfss_value> two{number_of(20.0), number_of(30.0)};
    const auto got = interpolate_value_list(slice, one, two, 0.5);
    GLINTFX_CHECK(got.has_value());
    if (got.has_value()) {
        const value_list_result &list = got.value();
        GLINTFX_CHECK(list.count == 4);
        GLINTFX_CHECK(std::abs(list.values[0].number - 15.0) < k_tolerance);
        GLINTFX_CHECK(std::abs(list.values[1].number - 20.0) < k_tolerance);
        GLINTFX_CHECK(std::abs(list.values[2].number - 15.0) < k_tolerance);
        GLINTFX_CHECK(std::abs(list.values[3].number - 20.0) < k_tolerance);
    }
}

// P5d: a real declaration, read by parse_declaration_list. Its values vector
// is the input of the list layer, and the mark survives the whole path.
GLINTFX_TEST(gltfx_value_interp_p5_real_declaration_reaches_the_list_layer) {
    const auto parsed =
        parse_declaration_list(gltfx_gfss_cursor{.source = "border-image-slice: 10 fill"});
    GLINTFX_CHECK(parsed.declarations.size() == 1);
    if (parsed.declarations.size() != 1) {
        return;
    }
    const auto &decl = parsed.declarations.front();
    GLINTFX_CHECK(decl.property == gltfx_gfss_property::border_image_slice);
    GLINTFX_CHECK(decl.form == gfss_declaration_value_form::values);
    const std::vector<gltfx_gfss_value> twenty_fill{number_of(20.0), keyword_of("fill")};
    check_four_sides_with_mark(interpolate_value_list(gltfx_gfss_property::border_image_slice,
                                                      decl.values, twenty_fill, 0.5),
                               15.0);
}

// P5e: a one-value contract with two components, and a comma-separated
// contract, are outside arity (named, never interpolated).
GLINTFX_TEST(gltfx_value_interp_p5_single_value_and_comma_contracts_refuse_arity) {
    const std::vector<gltfx_gfss_value> two_lengths{length_of(10.0, gltfx_gfss_length_unit::px),
                                                    length_of(20.0, gltfx_gfss_length_unit::px)};
    const std::vector<gltfx_gfss_value> one_length{length_of(30.0, gltfx_gfss_length_unit::px)};
    GLINTFX_CHECK(refused_with(
        interpolate_value_list(gltfx_gfss_property::width, two_lengths, one_length, 0.5),
        pair_verdict::refused_pending, pair_reason::outside_arity));
    const std::vector<gltfx_gfss_value> one_time{time_of(1.0, gltfx_gfss_time_unit::s)};
    const std::vector<gltfx_gfss_value> other_time{time_of(2.0, gltfx_gfss_time_unit::s)};
    GLINTFX_CHECK(refused_with(
        interpolate_value_list(gltfx_gfss_property::transition_duration, one_time, other_time, 0.5),
        pair_verdict::refused_pending, pair_reason::outside_arity));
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

// P6b: an integer result that leaves long long's range saturates at the
// bound instead of converting out of range (undefined behaviour in C++).
// The endpoints are exact: t == 0 gives `from` and t == 1 gives `to` even
// above 2^53, where a double cannot hold the integer. NaN t gives `from`.
GLINTFX_TEST(gltfx_value_interp_p6b_integers_saturate_and_endpoints_are_exact) {
    constexpr long long k_max = std::numeric_limits<long long>::max();
    constexpr long long k_min = std::numeric_limits<long long>::min();
    constexpr long long k_past_2_53 = (1LL << 53) + 1LL;
    const auto z = glintfx::style::gltfx_gfss_property::z_index;

    const auto nan_t = interpolate_value(z, integer_of(5), integer_of(9),
                                         std::numeric_limits<double>::quiet_NaN());
    GLINTFX_CHECK(nan_t.has_value() && nan_t.value().integer_value == 5);

    const auto extrapolated_up = interpolate_value(z, integer_of(0), integer_of(k_max), 2.0);
    GLINTFX_CHECK(extrapolated_up.has_value() && extrapolated_up.value().integer_value == k_max);
    const auto extrapolated_down = interpolate_value(z, integer_of(k_min), integer_of(0), -2.0);
    GLINTFX_CHECK(extrapolated_down.has_value() &&
                  extrapolated_down.value().integer_value == k_min);

    const auto max_half = interpolate_value(z, integer_of(k_max), integer_of(k_max), 0.5);
    GLINTFX_CHECK(max_half.has_value() && max_half.value().integer_value == k_max);
    const auto min_half = interpolate_value(z, integer_of(k_min), integer_of(k_min), 0.5);
    GLINTFX_CHECK(min_half.has_value() && min_half.value().integer_value == k_min);

    const auto max_at_zero = interpolate_value(z, integer_of(k_max), integer_of(0), 0.0);
    GLINTFX_CHECK(max_at_zero.has_value() && max_at_zero.value().integer_value == k_max);
    const auto min_at_one = interpolate_value(z, integer_of(0), integer_of(k_min), 1.0);
    GLINTFX_CHECK(min_at_one.has_value() && min_at_one.value().integer_value == k_min);

    const auto past_2_53_from = interpolate_value(z, integer_of(k_past_2_53), integer_of(0), 0.0);
    GLINTFX_CHECK(past_2_53_from.has_value() &&
                  past_2_53_from.value().integer_value == k_past_2_53);
    const auto past_2_53_to = interpolate_value(z, integer_of(0), integer_of(k_past_2_53), 1.0);
    GLINTFX_CHECK(past_2_53_to.has_value() && past_2_53_to.value().integer_value == k_past_2_53);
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

// P8: the eight colour properties of the registry, read by property, each
// going through the colour function of D1 (red to blue at t = 0.5, the
// Appendix A value of C3). The list is the eight sheet names, and it is
// compared both ways against the registry; zero swept fails (GL-40).
GLINTFX_TEST(gltfx_value_interp_p8_every_colour_property_uses_the_oklab_mix) {
    std::array<bool, 8> listed{};
    std::size_t swept = 0;
    std::size_t unlisted = 0;
    for (const property_value_contract &c : glintfx::style::detail::k_property_value_contracts) {
        if (!c.is_color) {
            continue;
        }
        const std::size_t index = colour_name_index(glintfx::style::gltfx_gfss_property_name(c.id));
        if (index == k_colour_sheet_names.size()) {
            ++unlisted;
            continue;
        }
        listed[index] = true;
        check_red_to_blue_midpoint(
            interpolate_color_property(c.id, colour_of(1, 0, 0, 1), colour_of(0, 0, 1, 1), 0.5));
        ++swept;
    }
    std::size_t listed_without_contract = 0;
    for (const bool seen : listed) {
        if (!seen) {
            ++listed_without_contract;
        }
    }
    std::println(
        "value_interp P8 colour properties swept: {}, unlisted: {}, listed without contract: {}",
        swept, unlisted, listed_without_contract);
    GLINTFX_CHECK(swept == 8);
    GLINTFX_CHECK(unlisted == 0);
    GLINTFX_CHECK(listed_without_contract == 0);
}

// P8 negative: a width is not a colour, and the colour entry says so by name.
GLINTFX_TEST(gltfx_value_interp_p8_a_non_colour_property_is_a_named_refusal) {
    const auto got = interpolate_color_property(gltfx_gfss_property::width, colour_of(1, 0, 0, 1),
                                                colour_of(0, 0, 1, 1), 0.5);
    GLINTFX_CHECK(
        refused_with(got, pair_verdict::refused_pending, pair_reason::not_a_color_property));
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
