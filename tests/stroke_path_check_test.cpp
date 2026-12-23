// SPDX-License-Identifier: AGPL-3.0-or-later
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

// stroke_path_check_test.cpp - R2D-STROKE-PATH, fatia S2: the pure check of one stroke_path() call
// (draw2d/stroke_path_check.hpp) as a CLOSED table of named cells. The expected verdict of each
// cell is written from the rules of .trabalho/revisao-2312/cto-stroke-s2.md (section 2), never read
// from the code's output. The rules, in order: 0 empty is nothing; 1 too many points by count; 2
// NaN, then infinity; 3 negative thickness or miter limit; 4 unknown unit, cap or join.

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

} // namespace

GLINTFX_TEST(stroke_path_check_empty_call_is_nothing_not_a_piece) {
    GLINTFX_CHECK(is_empty_stroke_path_call(0));
    GLINTFX_CHECK(!is_empty_stroke_path_call(1));
    GLINTFX_CHECK(!is_empty_stroke_path_call(k_two_pow_32));
}

GLINTFX_TEST(stroke_path_check_closed_table_of_the_cells) {
    const stroke_path_call empty = base_call({});
    const cell cells[] = {
        // Rule 0: an empty list is nothing, whatever else is wrong with the call.
        {"0a vazia com espessura NaN", set(empty, &stroke_path_call::thickness, k_nan),
         gltfx_draw_2d_refusal::none, "none"},
        // Rule 1: the count alone, before any value is read.
        {"1a 2^32 pontos com NaN no ponto",
         set(base_call(k_nan_pts), &stroke_path_call::point_count, k_two_pow_32),
         gltfx_draw_2d_refusal::too_many_vertices, "too_many_vertices"},
        {"1b 2^32 pontos com espessura negativa",
         set(set(base_call(k_line_pts), &stroke_path_call::point_count, k_two_pow_32),
             &stroke_path_call::thickness, -1.0),
         gltfx_draw_2d_refusal::too_many_vertices, "too_many_vertices"},
        {"1c 2^32 - 1 pontos com valores bons: aceito",
         set(base_call(k_line_pts), &stroke_path_call::point_count, std::uint64_t{0xFFFF'FFFFULL}),
         gltfx_draw_2d_refusal::none, "none"},
        // Rule 2: NaN first (points, thickness, miter limit, colour), then infinity.
        {"2a NaN no ponto", base_call(k_nan_pts), gltfx_draw_2d_refusal::not_a_number,
         "not_a_number"},
        {"2b NaN na espessura", set(base_call(k_line_pts), &stroke_path_call::thickness, k_nan),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2c NaN no limite do miter",
         set(base_call(k_line_pts), &stroke_path_call::miter_limit, k_nan),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2d NaN no alfa da cor",
         set(base_call(k_line_pts), &stroke_path_call::color,
             gltfx_rgba{1.0F, 1.0F, 1.0F, k_nan_f}),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2e infinito no ponto", base_call(k_inf_pts), gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2f infinito na espessura",
         set(base_call(k_line_pts), &stroke_path_call::thickness, k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2g infinito positivo no limite do miter",
         set(base_call(k_line_pts), &stroke_path_call::miter_limit, k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2h infinito negativo no limite do miter",
         set(base_call(k_line_pts), &stroke_path_call::miter_limit, -k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2i infinito no vermelho da cor",
         set(base_call(k_line_pts), &stroke_path_call::color,
             gltfx_rgba{k_inf_f, 1.0F, 1.0F, 1.0F}),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2j NaN no ponto antes de infinito na espessura",
         set(base_call(k_nan_pts), &stroke_path_call::thickness, k_inf),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2k NaN na cor antes de infinito no limite",
         set(set(base_call(k_line_pts), &stroke_path_call::miter_limit, k_inf),
             &stroke_path_call::color, gltfx_rgba{1.0F, 1.0F, 1.0F, k_nan_f}),
         gltfx_draw_2d_refusal::not_a_number, "not_a_number"},
        {"2l infinito no limite antes de espessura negativa",
         set(set(base_call(k_line_pts), &stroke_path_call::thickness, -1.0),
             &stroke_path_call::miter_limit, k_inf),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        {"2m infinito na espessura antes de limite negativo",
         set(set(base_call(k_line_pts), &stroke_path_call::thickness, k_inf),
             &stroke_path_call::miter_limit, -1.0),
         gltfx_draw_2d_refusal::infinite, "infinite"},
        // Rule 3: a thickness or a miter limit below zero (-0.0 is zero).
        {"3a espessura -1", set(base_call(k_line_pts), &stroke_path_call::thickness, -1.0),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3b limite do miter -1", set(base_call(k_line_pts), &stroke_path_call::miter_limit, -1.0),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3c espessura -0.0 e zero, nao negativa",
         set(base_call(k_line_pts), &stroke_path_call::thickness, -0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"3d limite -0.0 e zero, nao negativo",
         set(base_call(k_line_pts), &stroke_path_call::miter_limit, -0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"3e espessura negativa antes de ponta desconhecida",
         set(set(base_call(k_line_pts), &stroke_path_call::thickness, -1.0),
             &stroke_path_call::raw_cap, k_unknown_raw),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3f limite negativo antes de juncao desconhecida",
         set(set(base_call(k_line_pts), &stroke_path_call::miter_limit, -1.0),
             &stroke_path_call::raw_join, k_unknown_raw),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        {"3g limite negativo antes de unidade desconhecida",
         set(set(base_call(k_line_pts), &stroke_path_call::miter_limit, -1.0),
             &stroke_path_call::raw_unit, k_unknown_raw),
         gltfx_draw_2d_refusal::negative_size, "negative_size"},
        // Rule 4: a raw unit, cap or join outside its enumeration; the limit is read for every
        // join.
        {"4a unidade fora da enumeracao",
         set(base_call(k_line_pts), &stroke_path_call::raw_unit, k_unknown_raw),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
        {"4b ponta fora da enumeracao",
         set(base_call(k_line_pts), &stroke_path_call::raw_cap, k_unknown_raw),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
        {"4c junção fora da enumeracao",
         set(base_call(k_line_pts), &stroke_path_call::raw_join, std::uint8_t{3}),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
        {"4d junção 255 com limite 0.5 (campo invalido recusado sem uso)",
         set(set(base_call(k_line_pts), &stroke_path_call::raw_join, std::uint8_t{255}),
             &stroke_path_call::miter_limit, 0.5),
         gltfx_draw_2d_refusal::unknown_option, "unknown_option"},
        // Accepted: none of the rules applies.
        {"5a um ponto", base_call(k_one_pt), gltfx_draw_2d_refusal::none, "none"},
        {"5b tres pontos iguais", base_call(k_three_same), gltfx_draw_2d_refusal::none, "none"},
        {"5c limite 0.0", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5d limite 0.5", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 0.5),
         gltfx_draw_2d_refusal::none, "none"},
        {"5e limite 1.0", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 1.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5f limite 4.0", set(base_call(k_line_pts), &stroke_path_call::miter_limit, 4.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5g espessura zero", set(base_call(k_line_pts), &stroke_path_call::thickness, 0.0),
         gltfx_draw_2d_refusal::none, "none"},
        {"5h ponta flat num ponto so",
         set(base_call(k_one_pt), &stroke_path_call::raw_cap, std::uint8_t{0}),
         gltfx_draw_2d_refusal::none, "none"},
        {"5i maior valor de cada enumeracao",
         set(set(set(base_call(k_line_pts), &stroke_path_call::raw_unit, k_unit_pixel),
                 &stroke_path_call::raw_cap, k_cap_rounded),
             &stroke_path_call::raw_join, k_join_round),
         gltfx_draw_2d_refusal::none, "none"},
    };
    std::size_t counted = 0;
    std::size_t failed = 0;
    for (const cell &row : cells) {
        ++counted;
        const gltfx_draw_2d_refusal got = refusal_of_stroke_path_call(row.call);
        if (got != row.reason || glintfx::gltfx_draw_2d_refusal_name(got) != row.token) {
            ++failed;
            std::println("stroke_path_check_test: FALHOU a celula {}", row.name);
        }
    }
    std::println("stroke_path_check_test: celulas={} falhas={}", counted, failed);
    GLINTFX_CHECK_EQ(counted, std::size_t{37});
    GLINTFX_CHECK_EQ(failed, std::size_t{0});
}
