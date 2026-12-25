// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstdint>
#include <limits>
#include <print>
#include <span>
#include <string_view>

#include <glintfx/core/color.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>

#include "draw2d/polygon_call_check.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_call_check_test.cpp - R2D-FILL-POLYGON, P2 (D-WP1-0214, rules 0 to 4). The PURE check
// of one fill_polygon() call before any triangulation. The counts are passed apart from the data,
// so 2^32 points is tested without allocating (as triangle_list_check_test does).
//
// Enumeration CLOSED: one cell per rule and per boundary, printed as "casos=N" (GL-40: zero
// cases refuse the gate).
//
// RED, SEEN: before src/draw2d/polygon_call_check.{hpp,cpp} existed, this file did not compile.

using glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_rgba;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::is_empty_polygon_call;
using glintfx::draw2d::refusal_of_contour_ends;
using glintfx::draw2d::refusal_of_fill_rule_value;
using glintfx::draw2d::refusal_of_polygon_call;
using glintfx::draw2d::refusal_of_polygon_points_count;
using glintfx::draw2d::refusal_of_polygon_values;

namespace {

constexpr gltfx_rgba k_white{1.0F, 1.0F, 1.0F, 1.0F};
constexpr std::uint64_t k_max_points =
    0xFFFF'FFFFULL; // 2^32 - 1, the last count a 32-bit end holds

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("polygon_call_check_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

} // namespace

// Rule 0: an empty `points` is nothing, not a piece (D-WP1-0218).
GLINTFX_TEST(polygon_call_check_rule0_empty_points_is_nothing) {
    count_case(is_empty_polygon_call(0), "rule0: zero points is empty");
    count_case(!is_empty_polygon_call(1), "rule0: one point is not empty");
    count_case(refusal_of_polygon_call(0, {}, {}, k_white, 1) == gltfx_draw_2d_refusal::none,
               "rule0: empty call is not refused");
}

// Rule 1: more than 2^32 - 1 points is too_many_vertices, decided by the count alone.
GLINTFX_TEST(polygon_call_check_rule1_count_limit_is_by_count_alone) {
    count_case(refusal_of_polygon_points_count(k_max_points) == gltfx_draw_2d_refusal::none,
               "rule1: 2^32 - 1 points accepted");
    count_case(refusal_of_polygon_points_count(k_max_points + 1) ==
                   gltfx_draw_2d_refusal::too_many_vertices,
               "rule1: 2^32 points refused");
    count_case(refusal_of_polygon_points_count(std::numeric_limits<std::uint64_t>::max()) ==
                   gltfx_draw_2d_refusal::too_many_vertices,
               "rule1: 2^64 - 1 points refused");
    std::println("polygon_call_check_test: casos={}", g_cases);
}

// Rule 2: contour_ends empty, equal, decreasing, last smaller, last larger, empty outline in the
// middle, and an empty outline first.
GLINTFX_TEST(polygon_call_check_rule2_contour_ends_boundaries) {
    const std::span<const std::uint32_t> none_ends{};
    const std::uint32_t one_outline[] = {4};
    const std::uint32_t two_outlines[] = {2, 4};
    const std::uint32_t decreasing[] = {3, 2, 4};
    const std::uint32_t last_smaller[] = {2, 3};
    const std::uint32_t last_larger[] = {2, 5};
    const std::uint32_t empty_in_middle[] = {2, 2, 4};
    const std::uint32_t empty_first[] = {0, 4};
    const auto check = [](std::span<const std::uint32_t> ends, gltfx_draw_2d_refusal want,
                          std::string_view name) {
        count_case(refusal_of_contour_ends(ends, 4) == want, name);
    };
    check(none_ends, gltfx_draw_2d_refusal::none, "rule2: empty list is one outline");
    check(one_outline, gltfx_draw_2d_refusal::none, "rule2: one end equal to the count");
    check(two_outlines, gltfx_draw_2d_refusal::none, "rule2: two outlines");
    check(decreasing, gltfx_draw_2d_refusal::invalid_contour_ends, "rule2: decreasing");
    check(last_smaller, gltfx_draw_2d_refusal::invalid_contour_ends, "rule2: last smaller");
    check(last_larger, gltfx_draw_2d_refusal::invalid_contour_ends, "rule2: last larger");
    check(empty_in_middle, gltfx_draw_2d_refusal::none, "rule2: empty outline in the middle");
    check(empty_first, gltfx_draw_2d_refusal::none, "rule2: empty outline first");
}

// Rule 3: a NaN in any coordinate or colour is not_a_number; then an infinity is infinite; -0.0
// is accepted (it is a finite number).
GLINTFX_TEST(polygon_call_check_rule3_nan_then_infinite_and_negative_zero) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const gltfx_vec2_world ok_pts[] = {{0.0, 0.0}, {-0.0, 1.0}};
    count_case(refusal_of_polygon_values(ok_pts, k_white) == gltfx_draw_2d_refusal::none,
               "rule3: -0.0 accepted");
    const gltfx_vec2_world nan_x[] = {{nan, 0.0}};
    const gltfx_vec2_world nan_y[] = {{0.0, nan}};
    const gltfx_vec2_world inf_x[] = {{inf, 0.0}};
    const gltfx_vec2_world inf_y[] = {{0.0, -inf}};
    count_case(refusal_of_polygon_values(nan_x, k_white) == gltfx_draw_2d_refusal::not_a_number,
               "rule3: NaN in x");
    count_case(refusal_of_polygon_values(nan_y, k_white) == gltfx_draw_2d_refusal::not_a_number,
               "rule3: NaN in y");
    count_case(refusal_of_polygon_values(inf_x, k_white) == gltfx_draw_2d_refusal::infinite,
               "rule3: infinity in x");
    count_case(refusal_of_polygon_values(inf_y, k_white) == gltfx_draw_2d_refusal::infinite,
               "rule3: infinity in y");
    const gltfx_rgba nan_red{std::nanf(""), 1.0F, 1.0F, 1.0F};
    const gltfx_rgba inf_alpha{1.0F, 1.0F, 1.0F, std::numeric_limits<float>::infinity()};
    count_case(refusal_of_polygon_values(ok_pts, nan_red) == gltfx_draw_2d_refusal::not_a_number,
               "rule3: NaN in the colour");
    count_case(refusal_of_polygon_values(ok_pts, inf_alpha) == gltfx_draw_2d_refusal::infinite,
               "rule3: infinity in the colour");
    // NaN beats infinity across the whole call, wherever each one is.
    const gltfx_vec2_world inf_then_nan[] = {{inf, 0.0}, {nan, 0.0}};
    count_case(refusal_of_polygon_values(inf_then_nan, k_white) ==
                   gltfx_draw_2d_refusal::not_a_number,
               "rule3: a NaN after an infinity still wins");
}

// Rule 4: the rule is 0 or 1; anything else is unknown_option.
GLINTFX_TEST(polygon_call_check_rule4_rule_value_is_in_the_enumeration) {
    count_case(refusal_of_fill_rule_value(0) == gltfx_draw_2d_refusal::none, "rule4: nonzero");
    count_case(refusal_of_fill_rule_value(1) == gltfx_draw_2d_refusal::none, "rule4: even_odd");
    count_case(refusal_of_fill_rule_value(2) == gltfx_draw_2d_refusal::unknown_option,
               "rule4: 2 is unknown");
    count_case(refusal_of_fill_rule_value(255) == gltfx_draw_2d_refusal::unknown_option,
               "rule4: 255 is unknown");
}

// Order between rules, by pairs: two faults in one call, the first rule names the reason.
GLINTFX_TEST(polygon_call_check_order_between_rules_by_pairs) {
    const std::uint32_t bad_ends[] = {3, 2};
    const gltfx_vec2_world nan_pts[] = {{std::nan(""), 0.0}};
    const gltfx_vec2_world ok_pts[] = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}};
    // rule 1 before rule 2: a count above the limit wins over bad ends.
    count_case(refusal_of_polygon_call(k_max_points + 1, bad_ends, ok_pts, k_white, 1) ==
                   gltfx_draw_2d_refusal::too_many_vertices,
               "order: rule1 before rule2");
    // rule 2 before rule 3.
    count_case(refusal_of_polygon_call(2, bad_ends, nan_pts, k_white, 1) ==
                   gltfx_draw_2d_refusal::invalid_contour_ends,
               "order: rule2 before rule3");
    // rule 3 before rule 4.
    count_case(refusal_of_polygon_call(1, {}, nan_pts, k_white, 7) ==
                   gltfx_draw_2d_refusal::not_a_number,
               "order: rule3 before rule4");
    // and the first applicable reason is the one given, alone.
    count_case(refusal_of_polygon_call(4, {}, ok_pts, k_white, 7) ==
                   gltfx_draw_2d_refusal::unknown_option,
               "order: rule4 alone");
    std::println("polygon_call_check_test: casos={}", g_cases);
}
