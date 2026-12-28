// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/stroke_path_check.hpp"

#include <cmath>
#include <cstdint>
#include <span>

#include "draw2d/piece_refusal.hpp"
#include "draw2d/stroke_join_geometry.hpp"
#include "draw2d/stroke_unit.hpp"

// draw2d/stroke_path_check.cpp - R2D-STROKE-PATH, fatia S2: the check of stroke_path_check.hpp.
// Each rule is one function; the order of the rules is decided only in refusal_of_stroke_path_call.
namespace glintfx::draw2d {

namespace {

constexpr std::uint64_t k_max_points =
    0xFFFF'FFFFULL; // 2^32 - 1: the last value a 32-bit end holds

// Each enumeration is a switch over every value, with `return false;` after it. A value a newer
// glintfx adds is then refused, and never taken for a default (docs/api-conventions.md R4).
[[nodiscard]] bool is_known_cap(std::uint8_t raw) noexcept {
    switch (static_cast<glintfx::gltfx_line_cap>(raw)) {
    case glintfx::gltfx_line_cap::flat:
    case glintfx::gltfx_line_cap::square:
    case glintfx::gltfx_line_cap::rounded:
        return true;
    }
    return false;
}

[[nodiscard]] bool is_known_join(std::uint8_t raw) noexcept {
    switch (static_cast<join_style>(raw)) {
    case join_style::miter:
    case join_style::bevel:
    case join_style::round:
        return true;
    }
    return false;
}

[[nodiscard]] bool points_have_nan(std::span<const glintfx::gltfx_vec2_world> points) noexcept {
    for (const auto &p : points) {
        if (std::isnan(p.x) || std::isnan(p.y)) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool points_have_inf(std::span<const glintfx::gltfx_vec2_world> points) noexcept {
    for (const auto &p : points) {
        if (std::isinf(p.x) || std::isinf(p.y)) {
            return true;
        }
    }
    return false;
}

} // namespace

bool is_empty_stroke_path_call(std::uint64_t point_count) noexcept { return point_count == 0; }

gltfx_draw_2d_refusal refusal_of_stroke_path_count(std::uint64_t point_count) noexcept {
    return point_count > k_max_points ? gltfx_draw_2d_refusal::too_many_vertices
                                      : gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_values(const stroke_path_call &call) noexcept {
    const gltfx_draw_2d_refusal scalars =
        refusal_of_values(call.thickness, call.miter_limit, call.color.red, call.color.green,
                          call.color.blue, call.color.alpha);
    if (scalars == gltfx_draw_2d_refusal::not_a_number || points_have_nan(call.points)) {
        return gltfx_draw_2d_refusal::not_a_number;
    }
    if (scalars == gltfx_draw_2d_refusal::infinite || points_have_inf(call.points)) {
        return gltfx_draw_2d_refusal::infinite;
    }
    return gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_sizes(const stroke_path_call &call) noexcept {
    return (call.thickness < 0.0 || call.miter_limit < 0.0) ? gltfx_draw_2d_refusal::negative_size
                                                            : gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_options(const stroke_path_call &call) noexcept {
    const bool known =
        is_known_stroke_unit(static_cast<glintfx::gltfx_stroke_unit>(call.raw_unit)) &&
        is_known_cap(call.raw_cap) && is_known_join(call.raw_join);
    return known ? gltfx_draw_2d_refusal::none : gltfx_draw_2d_refusal::unknown_option;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_call(const stroke_path_call &call) noexcept {
    if (is_empty_stroke_path_call(call.point_count)) {
        return gltfx_draw_2d_refusal::none; // rule 0: nothing, not a piece
    }
    if (const auto r = refusal_of_stroke_path_count(call.point_count);
        r != gltfx_draw_2d_refusal::none) {
        return r;
    }
    if (const auto r = refusal_of_stroke_path_values(call); r != gltfx_draw_2d_refusal::none) {
        return r;
    }
    if (const auto r = refusal_of_stroke_path_sizes(call); r != gltfx_draw_2d_refusal::none) {
        return r;
    }
    return refusal_of_stroke_path_options(call);
}

} // namespace glintfx::draw2d
