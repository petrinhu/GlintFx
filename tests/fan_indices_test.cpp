// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>
#include <vector>

#include "draw2d/fan_indices.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// fan_indices_test.cpp - R2D-SHAPES, W9-B STROKE-FAN-ATOM: the two fans of draw2d/fan_indices.hpp.
// The two cases moved here from stroke_geometry_test and ellipse_triangles_test, their assertions
// unchanged, only the names of the functions and of the cases differ. The last case is the floor:
// it counts the cases of this file by their registered names, so a case that goes missing fails
// here and is not read as a smaller set. No GL, no window.

using glintfx::draw2d::k_largest_index_vertex_count;
using glintfx::draw2d::polygon_fan_index_count;
using glintfx::draw2d::write_polygon_fan_indices;
using glintfx::draw2d::write_rim_fan_indices;

GLINTFX_TEST(fan_indices_polygon_fan_of_a_convex_polygon) {
    GLINTFX_CHECK_EQ(polygon_fan_index_count(0U), std::size_t{0});
    GLINTFX_CHECK_EQ(polygon_fan_index_count(2U), std::size_t{0});
    GLINTFX_CHECK_EQ(polygon_fan_index_count(4U), std::size_t{6});
    GLINTFX_CHECK_EQ(polygon_fan_index_count(514U), std::size_t{1536});
    std::array<std::uint32_t, 6> four{};
    write_polygon_fan_indices(four);
    GLINTFX_CHECK(four == (std::array<std::uint32_t, 6>{0U, 1U, 2U, 0U, 2U, 3U}));
    std::array<std::uint32_t, 9> five{};
    write_polygon_fan_indices(five);
    GLINTFX_CHECK(five == (std::array<std::uint32_t, 9>{0U, 1U, 2U, 0U, 2U, 3U, 0U, 3U, 4U}));
}

GLINTFX_TEST(fan_indices_rim_fan_of_four_rim_points) {
    std::array<std::uint32_t, 12> out{};
    GLINTFX_CHECK_EQ(write_rim_fan_indices(4U, out), std::size_t{12});
    const std::array<std::uint32_t, 12> want{0U, 1U, 2U, 0U, 2U, 3U, 0U, 3U, 4U, 0U, 4U, 1U};
    GLINTFX_CHECK(out == want);
    std::array<std::uint32_t, 11> short_out{};
    GLINTFX_CHECK_EQ(write_rim_fan_indices(4U, short_out), std::size_t{0});
    const std::array<std::uint32_t, 11> untouched_11{};
    GLINTFX_CHECK(short_out == untouched_11);
    GLINTFX_CHECK_EQ(write_rim_fan_indices(0U, out), std::size_t{0});
}

GLINTFX_TEST(count_floor_of_the_cases_of_the_fan_indices) {
    // The registry holds every case of this binary; the floor counts those named as cases of this
    // file. The expected count, 2, is written before the code runs.
    const std::vector<glintfx::test::Case> &all = glintfx::test::all_cases();
    const std::size_t counted = static_cast<std::size_t>(std::ranges::count_if(
        all, [](const glintfx::test::Case &c) { return c.name.starts_with("fan_indices_"); }));
    std::println("fan_indices: casos={}", counted);
    GLINTFX_CHECK_EQ(counted, std::size_t{2});
    GLINTFX_CHECK(k_largest_index_vertex_count == std::size_t{0xFFFFFFFFU});
}
