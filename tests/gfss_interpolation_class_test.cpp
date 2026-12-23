// SPDX-License-Identifier: AGPL-3.0-or-later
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
// wave W9-B; CTO plan section 3.B, criteria I1 and I5). TDD witness:
// the expected table below is written by hand from the registry's
// "tipo" column, NOT read from the production table, so a wrong row in
// the implementation disagrees with it instead of agreeing with itself.
//
// I1 (closed enumeration): every property of the registry has a class;
// the count printed equals the registry total; a property with no row
// here, or a row with no property, fails. Zero properties swept fails.
// I5 (discrete): border-*-style is discrete, and the start value holds
// for t < 0.5 while the end value holds for t >= 0.5.

namespace {

using glintfx::style::gltfx_gfss_property;
using glintfx::style::gltfx_gfss_property_count;
using glintfx::style::gltfx_gfss_property_name;
using glintfx::style::detail::discrete_value_at;
using glintfx::style::detail::interpolation_class;
using glintfx::style::detail::interpolation_class_of;

constexpr interpolation_class D = interpolation_class::discrete;
constexpr interpolation_class N = interpolation_class::interpolable_number;
constexpr interpolation_class T = interpolation_class::interpolable_time;
constexpr interpolation_class C = interpolation_class::interpolable_color;
constexpr interpolation_class S = interpolation_class::interpolable_shadow_list;

struct expected_row {
    std::string_view sheet_name;
    interpolation_class expected;
};

// One row per registry property, in registry order. Raw composites the
// TODO does not enumerate as interpolable (transform, filter, clip-path,
// background-position, transform-origin, aspect-ratio,
// animation-iteration-count, ...) are DISCRETE here, a declared decision
// awaiting the CTO.
constexpr expected_row k_expected[] = {
    {"display", D},
    {"box-sizing", D},
    {"width", N},
    {"height", N},
    {"min-width", N},
    {"min-height", N},
    {"max-width", N},
    {"max-height", N},
    {"aspect-ratio", D},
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
    {"visibility", D},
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
    {"background-position", D},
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
    {"filter", D},
    {"backdrop-filter", D},
    {"box-shadow", S},
    {"clip-path", D},
    {"transform", D},
    {"transform-origin", D},
    {"pointer-events", D},
    {"transition-property", D},
    {"transition-duration", T},
    {"transition-timing-function", D},
    {"transition-delay", T},
    {"animation-name", D},
    {"animation-duration", T},
    {"animation-timing-function", D},
    {"animation-delay", T},
    {"animation-iteration-count", D},
    {"animation-direction", D},
    {"animation-fill-mode", D},
    {"animation-play-state", D},
    {"gltfx-Velocity", N},
    {"gltfx-Chaos_Seed", N},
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

GLINTFX_TEST(gfss_interpolation_class_property_outside_registry_is_discrete) {
    // 110 is past the last enumerator (103, so 104 properties) and still
    // inside the value range clang-tidy accepts for this enum (0..127).
    // A larger constant is rejected by the static analyser, not by the
    // classifier under test.
    const auto property = static_cast<gltfx_gfss_property>(110);
    GLINTFX_CHECK(static_cast<std::size_t>(property) >= gltfx_gfss_property_count);
    GLINTFX_CHECK(interpolation_class_of(property) == D);
}
