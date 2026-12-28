// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <span>
#include <type_traits>

#include <glintfx/core/polygon.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// fill_polygon_types_test.cpp - R2D-FILL-POLYGON, P1 (D-WP1-0209, D-WP1-0211, D-WP1-0212,
// D-WP1-0224). The value types the call reads: the rule and the outline list. Pure data: the
// layout of gltfx_polygon_world is the contract (GL-19), so these asserts hold it.
//
// RED, SEEN: before include/glintfx/core/polygon.hpp and draw2d/fill_rule.hpp existed, this file
// failed to compile on its own #include lines.

using glintfx::gltfx_fill_rule;
using glintfx::gltfx_polygon_world;

// D-WP1-0209 and D-WP1-0224: the rule's values are fixed, nonzero is the zero value, and the
// underlying type is one byte, so a value appended later is a new number at the end.
GLINTFX_TEST(fill_rule_values_are_fixed_and_nonzero_is_the_zero_value) {
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(gltfx_fill_rule::nonzero), std::uint8_t{0});
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(gltfx_fill_rule::even_odd), std::uint8_t{1});
    static_assert(std::is_same_v<std::underlying_type_t<gltfx_fill_rule>, std::uint8_t>);
    GLINTFX_CHECK(gltfx_fill_rule{} == gltfx_fill_rule::nonzero);
}

// D-WP1-0211 and D-WP1-0212: the list is two spans, points and contour_ends, and the empty list
// of contours is the default value of the struct (one outline made of all the points).
GLINTFX_TEST(polygon_world_is_two_spans_and_empty_by_default) {
    static_assert(std::is_trivially_copyable_v<gltfx_polygon_world>);
    static_assert(std::is_standard_layout_v<gltfx_polygon_world>);
    static_assert(std::is_same_v<decltype(gltfx_polygon_world::contour_ends),
                                 std::span<const std::uint32_t>>);
    const gltfx_polygon_world polygon{};
    GLINTFX_CHECK(polygon.points.empty());
    GLINTFX_CHECK(polygon.contour_ends.empty());
}
