// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_call_check.hpp"

#include <cmath>
#include <cstdint>

namespace glintfx::draw2d {

namespace {

constexpr std::uint64_t k_max_points =
    0xFFFF'FFFFULL; // 2^32 - 1: the last value a 32-bit end holds

bool color_has_nan(glintfx::gltfx_rgba c) noexcept {
    return std::isnan(c.red) || std::isnan(c.green) || std::isnan(c.blue) || std::isnan(c.alpha);
}

bool color_has_inf(glintfx::gltfx_rgba c) noexcept {
    return std::isinf(c.red) || std::isinf(c.green) || std::isinf(c.blue) || std::isinf(c.alpha);
}

bool points_have_nan(std::span<const glintfx::gltfx_vec2_world> points) noexcept {
    for (const auto &p : points) {
        if (std::isnan(p.x) || std::isnan(p.y)) {
            return true;
        }
    }
    return false;
}

bool points_have_inf(std::span<const glintfx::gltfx_vec2_world> points) noexcept {
    for (const auto &p : points) {
        if (std::isinf(p.x) || std::isinf(p.y)) {
            return true;
        }
    }
    return false;
}

} // namespace

bool is_empty_polygon_call(std::uint64_t point_count) noexcept { return point_count == 0; }

gltfx_draw_2d_refusal refusal_of_polygon_points_count(std::uint64_t point_count) noexcept {
    return point_count > k_max_points ? gltfx_draw_2d_refusal::too_many_vertices
                                      : gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_contour_ends(std::span<const std::uint32_t> contour_ends,
                                              std::uint64_t point_count) noexcept {
    if (contour_ends.empty()) {
        return gltfx_draw_2d_refusal::none; // one outline made of all the points
    }
    std::uint64_t previous = 0;
    for (const std::uint32_t end : contour_ends) {
        if (end < previous) {
            return gltfx_draw_2d_refusal::invalid_contour_ends;
        }
        previous = end;
    }
    return contour_ends.back() == point_count ? gltfx_draw_2d_refusal::none
                                              : gltfx_draw_2d_refusal::invalid_contour_ends;
}

gltfx_draw_2d_refusal refusal_of_polygon_values(std::span<const glintfx::gltfx_vec2_world> points,
                                                glintfx::gltfx_rgba color) noexcept {
    if (points_have_nan(points) || color_has_nan(color)) {
        return gltfx_draw_2d_refusal::not_a_number;
    }
    if (points_have_inf(points) || color_has_inf(color)) {
        return gltfx_draw_2d_refusal::infinite;
    }
    return gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_fill_rule_value(std::uint8_t raw_rule) noexcept {
    return raw_rule <= 1 ? gltfx_draw_2d_refusal::none : gltfx_draw_2d_refusal::unknown_option;
}

gltfx_draw_2d_refusal refusal_of_polygon_call(std::uint64_t point_count,
                                              std::span<const std::uint32_t> contour_ends,
                                              std::span<const glintfx::gltfx_vec2_world> points,
                                              glintfx::gltfx_rgba color,
                                              std::uint8_t raw_rule) noexcept {
    if (is_empty_polygon_call(point_count)) {
        return gltfx_draw_2d_refusal::none; // rule 0: nothing, not a piece
    }
    if (const auto r = refusal_of_polygon_points_count(point_count);
        r != gltfx_draw_2d_refusal::none) {
        return r;
    }
    if (const auto r = refusal_of_contour_ends(contour_ends, point_count);
        r != gltfx_draw_2d_refusal::none) {
        return r;
    }
    if (const auto r = refusal_of_polygon_values(points, color); r != gltfx_draw_2d_refusal::none) {
        return r;
    }
    return refusal_of_fill_rule_value(raw_rule);
}

} // namespace glintfx::draw2d
