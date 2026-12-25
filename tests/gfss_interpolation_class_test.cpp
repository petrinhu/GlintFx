// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <print>
#include <string_view>

#include <glintfx/gfss/property.hpp>

#include "gfss/interpolation_class.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_interpolation_class_test.cpp - ANIM-INTERPOLATE IN-1 (TODO.md,
// wave W9-B; CTO decision cto-in1-decisoes-2212, sections 1, 2.3, 4, 6.1
// and 7). The expected table is written by hand from the normative
// source of each class (section 2.3), never copied from the production
// table, so a wrong row in the implementation disagrees with it.
//
// I1 (closed enumeration): every registry property has a class; the
// per-class counts printed sum to the registry total; a class with zero
// properties fails; a property with no row, or a row with no property,
// fails; zero properties swept fails.
// I5 (discrete): border-*-style is discrete; the start value holds for
// t < 0.5 and the end value from t >= 0.5.
// I6 (shown wins, visibility and display): with exactly one shown end,
// the shown value holds in 0 < t < 1, the nearest end outside it.
// not_animatable is NOT discrete: an animation or transition property
// is not processed inside a keyframe, which is not the midpoint swap.

namespace {

using glintfx::style::gltfx_gfss_property;
using glintfx::style::gltfx_gfss_property_count;
using glintfx::style::gltfx_gfss_property_name;
using glintfx::style::detail::discrete_value_at;
using glintfx::style::detail::interpolation_class;
using glintfx::style::detail::interpolation_class_of;
using glintfx::style::detail::is_animatable;
using glintfx::style::detail::is_interpolable;
using glintfx::style::detail::shown_wins_value_at;

constexpr interpolation_class NA = interpolation_class::not_animatable;
constexpr interpolation_class D = interpolation_class::discrete;
constexpr interpolation_class SW = interpolation_class::discrete_shown_wins;
constexpr interpolation_class N = interpolation_class::interpolable_number;
constexpr interpolation_class C = interpolation_class::interpolable_color;
constexpr interpolation_class S = interpolation_class::interpolable_shadow_list;
constexpr interpolation_class TL = interpolation_class::interpolable_transform_list;
constexpr interpolation_class FL = interpolation_class::interpolable_filter_list;
constexpr interpolation_class BS = interpolation_class::interpolable_basic_shape;
constexpr interpolation_class P = interpolation_class::interpolable_position;
constexpr interpolation_class R = interpolation_class::interpolable_ratio;

struct expected_row {
    std::string_view sheet_name;
    interpolation_class expected = NA;
};

// One row per registry property, in registry order, written from the
// normative source of each class (CTO decision, section 2.3). The 12
// transition-* and animation-* rows are not_animatable (CSS Transitions
// 1 and CSS Animations 1: "not animatable"); display and visibility are
// shown-wins (MDN); the five composites follow their specs; gltfx-
// Chaos_Seed is discrete by a nominal exception (section 4.2).
constexpr expected_row k_expected[] = {
    {"display", SW},
    {"box-sizing", D},
    {"width", N},
    {"height", N},
    {"min-width", N},
    {"min-height", N},
    {"max-width", N},
    {"max-height", N},
    {"aspect-ratio", R},
    {"margin-top", N},
    {"margin-right", N},
    {"margin-bottom", N},
    {"margin-left", N},
    {"padding-top", N},
    {"padding-right", N},
    {"padding-bottom", N},
    {"padding-left", N},
    {"position", D},
    {"top", N},
    {"right", N},
    {"bottom", N},
    {"left", N},
    {"z-index", N},
    {"visibility", SW},
    {"overflow-x", D},
    {"overflow-y", D},
    {"flex-direction", D},
    {"flex-wrap", D},
    {"flex-grow", N},
    {"flex-shrink", N},
    {"flex-basis", N},
    {"justify-content", D},
    {"align-items", D},
    {"align-self", D},
    {"align-content", D},
    {"order", N},
    {"row-gap", N},
    {"column-gap", N},
    {"border-top-width", N},
    {"border-right-width", N},
    {"border-bottom-width", N},
    {"border-left-width", N},
    {"border-top-style", D},
    {"border-right-style", D},
    {"border-bottom-style", D},
    {"border-left-style", D},
    {"border-top-color", C},
    {"border-right-color", C},
    {"border-bottom-color", C},
    {"border-left-color", C},
    {"border-top-left-radius", N},
    {"border-top-right-radius", N},
    {"border-bottom-right-radius", N},
    {"border-bottom-left-radius", N},
    {"background-color", C},
    {"background-image", D},
    {"background-repeat", D},
    {"background-size", N},
    {"background-position", P},
    {"border-image-source", D},
    {"border-image-slice", N},
    {"border-image-width", N},
    {"border-image-outset", N},
    {"border-image-repeat", D},
    {"outline-width", N},
    {"outline-style", D},
    {"outline-color", C},
    {"outline-offset", N},
    {"image-rendering", D},
    {"color", C},
    {"font-family", D},
    {"font-size", N},
    {"line-height", N},
    {"letter-spacing", N},
    {"text-align", D},
    {"text-wrap-mode", D},
    {"text-overflow", D},
    {"text-shadow", S},
    {"gltfx-Text_Outline_Color", C},
    {"gltfx-Text_Outline_Width", N},
    {"content", D},
    {"opacity", N},
    {"mix-blend-mode", D},
    {"filter", FL},
    {"backdrop-filter", FL},
    {"box-shadow", S},
    {"clip-path", BS},
    {"transform", TL},
    {"transform-origin", P},
    {"pointer-events", D},
    {"transition-property", NA},
    {"transition-duration", NA},
    {"transition-timing-function", NA},
    {"transition-delay", NA},
    {"animation-name", NA},
    {"animation-duration", NA},
    {"animation-timing-function", NA},
    {"animation-delay", NA},
    {"animation-iteration-count", NA},
    {"animation-direction", NA},
    {"animation-fill-mode", NA},
    {"animation-play-state", NA},
    {"gltfx-Velocity", N},
    {"gltfx-Chaos_Seed", D},
};

// Every class of the enum, for the per-class count (CTO decision, 7.1).
constexpr interpolation_class k_all_classes[] = {
    NA, D, SW, N, C, S, TL, FL, BS, P, R,
};

} // namespace

GLINTFX_TEST(gfss_interpolation_class_table_has_one_row_per_registry_property) {
    GLINTFX_CHECK_EQ(gltfx_gfss_property_count, static_cast<std::size_t>(104));
    GLINTFX_CHECK_EQ(std::size(k_expected), gltfx_gfss_property_count);
    std::println("gfss_interpolation_class_table_has_one_row_per_registry_property: {} rows for {} "
                 "registry properties",
                 std::size(k_expected), gltfx_gfss_property_count);
}

GLINTFX_TEST(gfss_interpolation_class_sweeps_every_property_and_every_row_matches) {
    std::size_t swept = 0;
    std::size_t matched_rows = 0;
    for (std::size_t index = 0; index < gltfx_gfss_property_count; ++index) {
        const auto property = static_cast<gltfx_gfss_property>(index);
        const std::string_view name = gltfx_gfss_property_name(property);
        const expected_row *found = nullptr;
        for (const expected_row &row : k_expected) {
            if (row.sheet_name == name) {
                found = &row;
                break;
            }
        }
        // A property with no classification row fails here (I1).
        GLINTFX_CHECK(found != nullptr);
        if (found != nullptr) {
            GLINTFX_CHECK(interpolation_class_of(property) == found->expected);
            ++matched_rows;
        }
        ++swept;
    }
    GLINTFX_CHECK(swept > 0);
    GLINTFX_CHECK_EQ(swept, gltfx_gfss_property_count);
    // Every expected row was reached: a row without a property fails.
    GLINTFX_CHECK_EQ(matched_rows, std::size(k_expected));
    std::println("gfss_interpolation_class_sweeps_every_property_and_every_row_matches: {} of {} "
                 "registry properties swept, {} rows matched",
                 swept, gltfx_gfss_property_count, matched_rows);
}

GLINTFX_TEST(gfss_interpolation_class_counts_per_class_sum_to_the_registry_total) {
    std::size_t total = 0;
    std::size_t classes_with_zero = 0;
    std::println("gfss_interpolation_class_counts_per_class_sum_to_the_registry_total: per class:");
    for (const interpolation_class klass : k_all_classes) {
        std::size_t count = 0;
        for (std::size_t index = 0; index < gltfx_gfss_property_count; ++index) {
            if (interpolation_class_of(static_cast<gltfx_gfss_property>(index)) == klass) {
                ++count;
            }
        }
        total += count;
        if (count == 0) {
            ++classes_with_zero;
        }
        std::println("  class {}: {}", static_cast<int>(klass), count);
    }
    // A class with zero properties fails: no dead class survives (GL-17).
    GLINTFX_CHECK_EQ(classes_with_zero, static_cast<std::size_t>(0));
    GLINTFX_CHECK_EQ(total, gltfx_gfss_property_count);
    std::println("  sum {} of {} registry properties, {} classes", total, gltfx_gfss_property_count,
                 std::size(k_all_classes));
}

GLINTFX_TEST(gfss_interpolation_class_not_animatable_is_distinct_from_discrete) {
    // The 12 transition-* and animation-* properties.
    for (const gltfx_gfss_property property :
         {gltfx_gfss_property::transition_property, gltfx_gfss_property::transition_duration,
          gltfx_gfss_property::transition_timing_function, gltfx_gfss_property::transition_delay,
          gltfx_gfss_property::animation_name, gltfx_gfss_property::animation_duration,
          gltfx_gfss_property::animation_timing_function, gltfx_gfss_property::animation_delay,
          gltfx_gfss_property::animation_iteration_count, gltfx_gfss_property::animation_direction,
          gltfx_gfss_property::animation_fill_mode, gltfx_gfss_property::animation_play_state}) {
        GLINTFX_CHECK(interpolation_class_of(property) == NA);
        GLINTFX_CHECK(!is_animatable(interpolation_class_of(property)));
        GLINTFX_CHECK(!is_interpolable(interpolation_class_of(property)));
    }
    // A discrete property is animatable (it swaps at the midpoint).
    GLINTFX_CHECK(is_animatable(D));
    GLINTFX_CHECK(!is_interpolable(D));
    GLINTFX_CHECK(!is_animatable(NA));
    GLINTFX_CHECK(NA != D);
}

GLINTFX_TEST(gfss_interpolation_class_gltfx_chaos_seed_is_discrete_by_nominal_exception) {
    // The contract accepts <integer> here, which the mechanical rule would
    // make interpolable. A seed is a NAME, not a magnitude: neighbouring seeds
    // are not neighbouring values, and a long long above 2^53 is not exact in
    // a double (CTO decision, section 4.2). Reverting is one row here and one
    // in the implementation.
    GLINTFX_CHECK(interpolation_class_of(gltfx_gfss_property::gltfx_chaos_seed) == D);
}

GLINTFX_TEST(gfss_interpolation_class_border_style_is_discrete) {
    for (const gltfx_gfss_property property :
         {gltfx_gfss_property::border_top_style, gltfx_gfss_property::border_right_style,
          gltfx_gfss_property::border_bottom_style, gltfx_gfss_property::border_left_style}) {
        GLINTFX_CHECK(interpolation_class_of(property) == D);
    }
}

GLINTFX_TEST(gfss_interpolation_class_discrete_swaps_at_the_midpoint) {
    const std::string_view start = "none";
    const std::string_view end = "solid";
    GLINTFX_CHECK(discrete_value_at(start, end, 0.0) == start);
    GLINTFX_CHECK(discrete_value_at(start, end, 0.25) == start);
    GLINTFX_CHECK(discrete_value_at(start, end, 0.4999) == start);
    GLINTFX_CHECK(discrete_value_at(start, end, 0.5) == end);
    GLINTFX_CHECK(discrete_value_at(start, end, 0.75) == end);
    GLINTFX_CHECK(discrete_value_at(start, end, 1.0) == end);
    std::println("gfss_interpolation_class_discrete_swaps_at_the_midpoint: 6 instants checked");
}

GLINTFX_TEST(gfss_interpolation_class_shown_wins_visibility_hidden_to_visible_and_back) {
    // I6, instants calculated by hand (CTO decision, section 7.3).
    const std::string_view visible = "visible";
    const std::string_view hidden = "hidden";
    int checked = 0;
    // visible -> hidden: visible holds for 0 < t < 1, the nearest end outside.
    GLINTFX_CHECK(shown_wins_value_at(visible, hidden, true, false, 0.0) == visible);
    GLINTFX_CHECK(shown_wins_value_at(visible, hidden, true, false, 0.0001) == visible);
    GLINTFX_CHECK(shown_wins_value_at(visible, hidden, true, false, 0.5) == visible);
    GLINTFX_CHECK(shown_wins_value_at(visible, hidden, true, false, 0.9999) == visible);
    GLINTFX_CHECK(shown_wins_value_at(visible, hidden, true, false, 1.0) == hidden);
    GLINTFX_CHECK(shown_wins_value_at(visible, hidden, true, false, -0.1) == visible);
    GLINTFX_CHECK(shown_wins_value_at(visible, hidden, true, false, 1.1) == hidden);
    checked += 7;
    // hidden -> visible (the reverse sense, same instants).
    GLINTFX_CHECK(shown_wins_value_at(hidden, visible, false, true, 0.0) == hidden);
    GLINTFX_CHECK(shown_wins_value_at(hidden, visible, false, true, 0.0001) == visible);
    GLINTFX_CHECK(shown_wins_value_at(hidden, visible, false, true, 0.5) == visible);
    GLINTFX_CHECK(shown_wins_value_at(hidden, visible, false, true, 0.9999) == visible);
    GLINTFX_CHECK(shown_wins_value_at(hidden, visible, false, true, 1.0) == visible);
    GLINTFX_CHECK(shown_wins_value_at(hidden, visible, false, true, -0.1) == hidden);
    GLINTFX_CHECK(shown_wins_value_at(hidden, visible, false, true, 1.1) == visible);
    checked += 7;
    std::println("gfss_interpolation_class_shown_wins_visibility_hidden_to_visible_and_back: {} "
                 "instants checked",
                 checked);
}

GLINTFX_TEST(gfss_interpolation_class_shown_wins_display_block_flex_swaps_at_midpoint) {
    // Both ends shown: nothing to win, the midpoint swap applies (I6).
    const std::string_view block = "block";
    const std::string_view flex = "flex";
    GLINTFX_CHECK(shown_wins_value_at(block, flex, true, true, 0.0) == block);
    GLINTFX_CHECK(shown_wins_value_at(block, flex, true, true, 0.4999) == block);
    GLINTFX_CHECK(shown_wins_value_at(block, flex, true, true, 0.5) == flex);
    GLINTFX_CHECK(shown_wins_value_at(block, flex, true, true, 1.0) == flex);
    std::println("gfss_interpolation_class_shown_wins_display_block_flex_swaps_at_midpoint: 4 "
                 "instants checked");
}

GLINTFX_TEST(gfss_interpolation_class_shown_wins_display_none_to_block_shows_early) {
    // display: none is not shown; block is. block shows from 0 < t < 1 on.
    const std::string_view none = "none";
    const std::string_view block = "block";
    int checked = 0;
    GLINTFX_CHECK(shown_wins_value_at(none, block, false, true, 0.0) == none);
    GLINTFX_CHECK(shown_wins_value_at(none, block, false, true, 0.0001) == block);
    GLINTFX_CHECK(shown_wins_value_at(none, block, false, true, 0.5) == block);
    GLINTFX_CHECK(shown_wins_value_at(none, block, false, true, 1.0) == block);
    checked += 4;
    // block -> none: block holds for 0 < t < 1.
    GLINTFX_CHECK(shown_wins_value_at(block, none, true, false, 0.0) == block);
    GLINTFX_CHECK(shown_wins_value_at(block, none, true, false, 0.0001) == block);
    GLINTFX_CHECK(shown_wins_value_at(block, none, true, false, 0.9999) == block);
    GLINTFX_CHECK(shown_wins_value_at(block, none, true, false, 1.0) == none);
    checked += 4;
    std::println("gfss_interpolation_class_shown_wins_display_none_to_block_shows_early: {} "
                 "instants checked",
                 checked);
}

GLINTFX_TEST(gfss_interpolation_class_property_outside_registry_is_discrete) {
    // 110 is past the last enumerator (103, so 104 properties). The cast is
    // deliberate: this case tests the classifier's fail-safe for a value
    // outside the registry, so the analyser's EnumCastOutOfRange finding
    // is expected here and is silenced on this line only.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: value under test
    const auto property = static_cast<gltfx_gfss_property>(110);
    GLINTFX_CHECK(static_cast<std::size_t>(property) >= gltfx_gfss_property_count);
    GLINTFX_CHECK(interpolation_class_of(property) == D);
}
