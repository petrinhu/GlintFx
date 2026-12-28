// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <print>
#include <span>
#include <string_view>

#include <glintfx/core/color.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>

#include "draw2d/stroke_path_check.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// stroke_path_check_test.cpp - R2D-STROKE-PATH, slice S2: the pure check of one stroke_path() call
// (draw2d/stroke_path_check.hpp) as a CLOSED table of named cells. The expected verdict of each
// cell is written from the rules of .trabalho/revisao-2312/cto-stroke-s2.md (section 2), never read
// from the code's output. The rules, in order: 0 empty is nothing; 1 too many points by count; 2
// NaN, then infinity; 3 negative thickness or miter limit; 4 unknown unit, cap or join. The cells
// of rule 5 are the accepted calls, where none of the rules applies.

using glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_rgba;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::is_empty_stroke_path_call;
using glintfx::draw2d::refusal_of_stroke_path_call;
using glintfx::draw2d::stroke_path_call;

namespace {

constexpr double k_nan = std::numeric_limits<double>::quiet_NaN();
constexpr double k_inf = std::numeric_limits<double>::infinity();
constexpr float k_nan_f = std::numeric_limits<float>::quiet_NaN();
constexpr float k_inf_f = std::numeric_limits<float>::infinity();
constexpr std::uint64_t k_two_pow_32 = 1ULL << 32;

// The raw values of the enumerations (S1 join order: miter 0, bevel 1, round 2).
constexpr std::uint8_t k_unit_pixel = 1;
constexpr std::uint8_t k_cap_rounded = 2;
constexpr std::uint8_t k_join_round = 2;
constexpr std::uint8_t k_unknown_raw = 9;

constexpr gltfx_rgba k_white{1.0F, 1.0F, 1.0F, 1.0F};

constexpr std::array<gltfx_vec2_world, 2> k_line_pts{{{10.0, 10.0}, {50.0, 10.0}}};
constexpr std::array<gltfx_vec2_world, 2> k_nan_pts{{{k_nan, 10.0}, {50.0, 10.0}}};
constexpr std::array<gltfx_vec2_world, 2> k_inf_pts{{{10.0, 10.0}, {50.0, k_inf}}};
constexpr std::array<gltfx_vec2_world, 1> k_one_pt{{{10.0, 10.0}}};
constexpr std::array<gltfx_vec2_world, 3> k_three_same{{{10.0, 10.0}, {10.0, 10.0}, {10.0, 10.0}}};

[[nodiscard]] stroke_path_call base_call(std::span<const gltfx_vec2_world> pts) {
    stroke_path_call call;
    call.point_count = pts.size();
    call.points = pts;
    call.thickness = 4.0;
    call.miter_limit = 4.0;
    call.color = k_white;
    return call;
}

// Sets one field of a call, by member pointer: one line per cell, no copy of the whole call.
template <typename Value>
[[nodiscard]] stroke_path_call set(stroke_path_call call, Value stroke_path_call::*field,
                                   Value value) {
    call.*field = value;
    return call;
}

struct cell {
    const char *name = nullptr;
    stroke_path_call call{};
    gltfx_draw_2d_refusal reason = gltfx_draw_2d_refusal::none;
    std::string_view token;
};

// Rule 0: an empty list is nothing, whatever else is wrong with the call.
[[nodiscard]] std::array<cell, 1> rule_0_empty_list() {
    const stroke_path_call empty = base_call({});
    return {{
        {"0a empty with NaN thickness", set(empty, &stroke_path_call::thickness, k_nan),
         gltfx_draw_2d_refusal::none, "none"},
    }};
}

// Rule 1: the count alone, before any value is read.
[[nodiscard]] std::array<cell, 3> rule_1_point_count() {
    return {{
        {"1a 2^32 points with NaN in a point",
         set(base_call(k_nan_pts), &stroke_path_call::point_count, k_two_pow_32),
         gltfx_draw_2d_refusal::too_many_vertices, "too_many_vertices"},
        {"1b 2^32 points with negative thickness",
         set(set(base_call(k_line_pts), &stroke_path_call::point_count, k_two_pow_32),
             &stroke_path_call::thickness, -1.0),
         gltfx_draw_2d_refusal::too_many_vertices, "too_many_vertices"},
        {"1c 2^32 - 1 points with good values: accepted",
         set(base_call(k_line_pts), &stroke_path_call::point_count, std::uint64_t{0xFFFF'FFFFULL}),
         gltfx_draw_2d_refusal::none, "none"},
    }};
}

// Rule 2a: NaN first (points, thickness, miter limit, colour), then infinity.
[[nodiscard]] std::array<cell, 9> rule_2a_nan_then_infinity() {
    return {{
        {"2a NaN in a point", base_call(k_nan_pts), gltfx_draw_2d_refusal::not_a_number,
         "not_a_number"},
        {"2b NaN in thickness", set(base_call(k_line_pts), &stroke_path_call::thickness, k_nan),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2c NaN in miter limit", set(base_call(k_line_pts), &stroke_path_call::miter_limit, k_nan),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2d NaN in color alpha",
         set(base_call(k_line_pts), &stroke_path_call::color,
             gltfx_rgba{1.0F, 1.0F, 1.0F, k_nan_f}),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2e infinity in a point", base_call(k_inf_pts), gltfx_draw_2d_refusal::infinite,
         "infinite"},
        {"2f infinity in thickness",
         set(base_call(k_line_pts), &stroke_path_call::thickness, k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2g positive infinity in miter limit",
         set(base_call(k_line_pts), &stroke_path_call::miter_limit, k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2h negative infinity in miter limit",
         set(base_call(k_line_pts), &stroke_path_call::miter_limit, -k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2i infinity in color red",
         set(base_call(k_line_pts), &stroke_path_call::color,
             gltfx_rgba{k_inf_f, 1.0F, 1.0F, 1.0F}),
         gltfx_draw_2d_refusal::infinite, "infinite"},
    }};
}

// Rule 2b: the rest of rule 2, NaN before infinity in one call and the reverse order.
[[nodiscard]] std::array<cell, 4> rule_2b_nan_then_infinity() {
    return {{
        {"2j NaN in a point before infinity in thickness",
         set(base_call(k_nan_pts), &stroke_path_call::thickness, k_inf),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2k NaN in color before infinity in limit",
         set(set(base_call(k_line_pts), &stroke_path_call::miter_limit, k_inf),
             &stroke_path_call::color, gltfx_rgba{1.0F, 1.0F, 1.0F, k_nan_f}),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2l infinity in limit before negative thickness",
         set(set(base_call(k_line_pts), &stroke_path_call::thickness, -1.0),
             &stroke_path_call::miter_limit, k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2m infinity in thickness before negative limit",
         set(set(base_call(k_line_pts), &stroke_path_call::thickness, k_inf),
             &stroke_path_call::miter_limit, -1.0),
         gltfx_draw_2d_refusal::infinite, "infinite"},
    }};
}

// Rule 3: a thickness or a miter limit below zero (-0.0 is zero).
[[nodiscard]] std::array<cell, 7> rule_3_negative_size() {
    return {{
        {"3a thickness -1", set(base_call(k_line_pts), &stroke_path_call::thickness, -1.0),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3b miter limit -1", set(base_call(k_line_pts), &stroke_path_call::miter_limit, -1.0),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3c thickness -0.0 is zero, not negative",
         set(base_call(k_line_pts), &stroke_path_call::thickness, -0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"3d miter limit -0.0 is zero, not negative",
         set(base_call(k_line_pts), &stroke_path_call::miter_limit, -0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"3e negative thickness before unknown cap",
         set(set(base_call(k_line_pts), &stroke_path_call::thickness, -1.0),
             &stroke_path_call::raw_cap, k_unknown_raw),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3f negative miter limit before unknown join",
         set(set(base_call(k_line_pts), &stroke_path_call::miter_limit, -1.0),
             &stroke_path_call::raw_join, k_unknown_raw),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3g negative miter limit before unknown unit",
         set(set(base_call(k_line_pts), &stroke_path_call::miter_limit, -1.0),
             &stroke_path_call::raw_unit, k_unknown_raw),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
    }};
}

// Rule 4: a raw unit, cap or join outside its enumeration; the limit is read for every join.
[[nodiscard]] std::array<cell, 4> rule_4_unknown_option() {
    return {{
        {"4a unit outside the enumeration",
         set(base_call(k_line_pts), &stroke_path_call::raw_unit, k_unknown_raw),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
        {"4b cap outside the enumeration",
         set(base_call(k_line_pts), &stroke_path_call::raw_cap, k_unknown_raw),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
        {"4c join outside the enumeration",
         set(base_call(k_line_pts), &stroke_path_call::raw_join, std::uint8_t{3}),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
        {"4d join 255 with limit 0.5 (invalid field refused without use)",
         set(set(base_call(k_line_pts), &stroke_path_call::raw_join, std::uint8_t{255}),
             &stroke_path_call::miter_limit, 0.5),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
    }};
}

// Rule 5 (accepted): none of the rules above applies.
[[nodiscard]] std::array<cell, 9> accepted_calls() {
    return {{
        {"5a one point", base_call(k_one_pt), gltfx_draw_2d_refusal::none, "none"},
        {"5b three equal points", base_call(k_three_same), gltfx_draw_2d_refusal::none, "none"},
        {"5c limit 0.0", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5d limit 0.5", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 0.5),
         gltfx_draw_2d_refusal::none, "none"},
        {"5e limit 1.0", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 1.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5f limit 4.0", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 4.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5g zero thickness", set(base_call(k_line_pts), &stroke_path_call::thickness, 0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5h flat cap on a single point",
         set(base_call(k_one_pt), &stroke_path_call::raw_cap, std::uint8_t{0}),
         gltfx_draw_2d_refusal::none, "none"},
        {"5i largest value of each enumeration",
         set(set(set(base_call(k_line_pts), &stroke_path_call::raw_unit, k_unit_pixel),
                 &stroke_path_call::raw_cap, k_cap_rounded),
             &stroke_path_call::raw_join, k_join_round),
         gltfx_draw_2d_refusal::none, "none"},
    }};
}

// Runs every cell of one rule group against the check, counting cells and failures.
template <std::size_t N>
void check_group(const std::array<cell, N> &cells, std::size_t &counted, std::size_t &failed) {
    for (const cell &row : cells) {
        ++counted;
        const gltfx_draw_2d_refusal got = refusal_of_stroke_path_call(row.call);
        if (got != row.reason || glintfx::gltfx_draw_2d_refusal_name(got) != row.token) {
            ++failed;
            std::println("stroke_path_check_test: FAILED cell {}", row.name);
        }
    }
}

} // namespace

GLINTFX_TEST(stroke_path_check_empty_call_is_nothing_not_a_piece) {
    GLINTFX_CHECK(is_empty_stroke_path_call(0));
    GLINTFX_CHECK(!is_empty_stroke_path_call(1));
    GLINTFX_CHECK(!is_empty_stroke_path_call(k_two_pow_32));
}

GLINTFX_TEST(stroke_path_check_closed_table_of_the_cells) {
    std::size_t counted = 0;
    std::size_t failed = 0;
    check_group(rule_0_empty_list(), counted, failed);
    check_group(rule_1_point_count(), counted, failed);
    check_group(rule_2a_nan_then_infinity(), counted, failed);
    check_group(rule_2b_nan_then_infinity(), counted, failed);
    check_group(rule_3_negative_size(), counted, failed);
    check_group(rule_4_unknown_option(), counted, failed);
    check_group(accepted_calls(), counted, failed);
    std::println("stroke_path_check_test: cells={} failures={}", counted, failed);
    GLINTFX_CHECK_EQ(counted, std::size_t{37});
    GLINTFX_CHECK_EQ(failed, std::size_t{0});
}
