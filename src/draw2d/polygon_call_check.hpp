// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/color.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>

// draw2d/polygon_call_check.hpp - R2D-FILL-POLYGON, P2 (D-WP1-0214, rules 0 to 4). The PURE check
// of one fill_polygon() call, before any triangulation. It takes the counts apart from the data,
// so 2^32 points is tested without allocating. Pure: no GL, no operating system, allocates nothing,
// throws nothing.
//
// THE RULES, in the order they are applied (the first that applies gives the reason, the call is
// refused whole, once):
//   0. an empty `points` is NOTHING: not a piece, not counted (D-WP1-0218);
//   1. more than 2^32 - 1 points: too_many_vertices (decided by the count alone);
//   2. contour_ends not empty and decreasing somewhere, or its last value different from the point
//      count: invalid_contour_ends;
//   3. a NaN in any point or in the colour: not_a_number; then an infinity in any of them:
//   infinite;
//   4. a rule outside gltfx_fill_rule (its raw value above 1): unknown_option.
// Rule 5 (pixel position out of range) and rule 6 (too many crossings) need the batch transform and
// the sweep: they are asked later, in the triangulation (D-WP1-0225).
namespace glintfx::draw2d {

// Rule 0: true when the call has no points (nothing to draw, nothing to count).
[[nodiscard]] bool is_empty_polygon_call(std::uint64_t point_count) noexcept;

// Rule 1, by the count alone.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_polygon_points_count(std::uint64_t point_count) noexcept;

// Rule 2: the list of contour ends against the point count.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_contour_ends(std::span<const std::uint32_t> contour_ends,
                        std::uint64_t point_count) noexcept;

// Rule 3: the points first, then the colour, in the order of the vocabulary.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_polygon_values(std::span<const glintfx::gltfx_vec2_world> points,
                          glintfx::gltfx_rgba color) noexcept;

// Rule 4: the raw value of the rule, as the caller received it.
[[nodiscard]] gltfx_draw_2d_refusal refusal_of_fill_rule_value(std::uint8_t raw_rule) noexcept;

// Rules 0 to 4, in order, for one whole call. `points` may be shorter than `point_count` only in
// a test that passes the count apart; the library always passes the span's own size.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_polygon_call(std::uint64_t point_count, std::span<const std::uint32_t> contour_ends,
                        std::span<const glintfx::gltfx_vec2_world> points,
                        glintfx::gltfx_rgba color, std::uint8_t raw_rule) noexcept;

} // namespace glintfx::draw2d
