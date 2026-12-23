// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/stroke_path_check.hpp"

// draw2d/stroke_path_check.cpp - R2D-STROKE-PATH, fatia S2: the check of stroke_path_check.hpp.
// RED STUB: every call is accepted. The rules are written in the green commit, after the test.
namespace glintfx::draw2d {

bool is_empty_stroke_path_call(std::uint64_t point_count) noexcept { return point_count == 0; }

gltfx_draw_2d_refusal refusal_of_stroke_path_count(std::uint64_t point_count) noexcept {
    static_cast<void>(point_count);
    return gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_values(const stroke_path_call &call) noexcept {
    static_cast<void>(call);
    return gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_sizes(const stroke_path_call &call) noexcept {
    static_cast<void>(call);
    return gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_options(const stroke_path_call &call) noexcept {
    static_cast<void>(call);
    return gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_stroke_path_call(const stroke_path_call &call) noexcept {
    static_cast<void>(call);
    return gltfx_draw_2d_refusal::none;
}

} // namespace glintfx::draw2d
