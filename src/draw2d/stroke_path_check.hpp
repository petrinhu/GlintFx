// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/color.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>

// draw2d/stroke_path_check.hpp - R2D-STROKE-PATH, fatia S2: the PURE check of one stroke_path()
// call (rules 0 to 4 of .trabalho/revisao-2312/cto-stroke-s2.md, section 2). It knows nothing of
// GL, of the window, of the transform or of the report: it takes the count apart from the points,
// so 2^32 points is tested without allocating anything. Pure: no GL, no operating system, allocates
// nothing, throws nothing.
//
// THE RULES, in the order they are applied (the first that applies gives the reason; the call is
// refused whole, once):
//   0. an empty list (point_count 0) is NOTHING: not a piece, not counted. The atom answers `none`;
//      the caller asks is_empty_stroke_path_call() first and does not count the call;
//   1. more than 2^32 - 1 points: too_many_vertices, decided by the count alone;
//   2. a NaN in a point, in the thickness, in the miter limit or in the colour: not_a_number; then
//      an infinity in any of them: infinite;
//   3. a thickness or a miter limit below zero (-0.0 is zero): negative_size;
//   4. a raw unit, cap or join outside its enumeration: unknown_option. The miter limit is read for
//      every join, so a field that is wrong and unused is still refused.
//
// NOT A REFUSAL: one point, N equal points, a thickness of zero, a miter limit in [0, 1) (every
// corner is then a bevel, see stroke_join_geometry.hpp) and the flat cap on a single point. Those
// are shapes of zero area or bevels, drawn and covering no pixel where they cover none. Rules 5 and
// 6 (pixel position out of range; the join's vertex count) need the transform and the geometry, and
// are asked later (S4 and S3).
namespace glintfx::draw2d {

// The whole input of one stroke_path() call, in one value (GL-17: four parameters at most).
// `point_count` is kept apart from `points` so that a count above 2^32 - 1 is refused without a
// span that long. The raw fields are the caller's values, not yet checked against the enumerations.
// The join raw values follow the order of join_style in stroke_join_geometry.hpp: miter 0,
// bevel 1, round 2.
struct stroke_path_call {
    std::uint64_t point_count = 0;
    std::span<const glintfx::gltfx_vec2_world> points{};
    double thickness = 0.0;
    double miter_limit = 4.0;
    glintfx::gltfx_rgba color{};
    std::uint8_t raw_unit = 0;
    std::uint8_t raw_cap = 0;
    std::uint8_t raw_join = 0;
};

// Rule 0: true when the call has no points (nothing to draw, nothing to count).
[[nodiscard]] bool is_empty_stroke_path_call(std::uint64_t point_count) noexcept;

// Rule 1, by the count alone.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_stroke_path_count(std::uint64_t point_count) noexcept;

// Rule 2: NaN anywhere in the call first, then an infinity anywhere in it.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_stroke_path_values(const stroke_path_call &call) noexcept;

// Rule 3: a thickness or a miter limit below zero.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_stroke_path_sizes(const stroke_path_call &call) noexcept;

// Rule 4: a raw unit, cap or join outside its enumeration, and the miter limit read for every join.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_stroke_path_options(const stroke_path_call &call) noexcept;

// Rules 0 to 4, in order, for one whole call.
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_stroke_path_call(const stroke_path_call &call) noexcept;

} // namespace glintfx::draw2d
