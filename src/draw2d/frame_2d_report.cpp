// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/draw2d/frame_2d_report.hpp>

#include <array>
#include <cstddef>
#include <string_view>

namespace glintfx {

namespace {

// One name per enumerator, in value order. The table is indexed by the enum's value, so a name
// cannot drift from its value; the static_assert ties its length to the last enumerator.
constexpr std::array<std::string_view, 18> kRefusalNames = {
    "none",
    "not_a_number",
    "infinite",
    "negative_size",
    "index_out_of_range",
    "count_not_multiple_of_three",
    "unknown_option",
    "too_many_vertices",
    "pixel_position_out_of_range",
    "texture_not_open",
    "texture_other_renderer",
    "region_out_of_range",
    "degenerate_quad",
    "stencil_unavailable",
    "stale_region",
    "region_other_atlas",
    "invalid_contour_ends",
    "too_many_crossings",
};

static_assert(kRefusalNames.size() ==
              static_cast<std::size_t>(gltfx_draw_2d_refusal::too_many_crossings) + 1);

} // namespace

std::string_view gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal reason) noexcept {
    const auto index = static_cast<std::size_t>(reason);
    if (index >= kRefusalNames.size()) {
        return "unknown"; // a value a NEWER glintfx produced (docs/api-conventions.md R4)
    }
    return kRefusalNames[index];
}

namespace {

// One name per gltfx_clip_refusal value, in value order (the same rule as the refusal names above).
constexpr std::array<std::string_view, 7> kClipRefusalNames = {
    "none", "invalid_value", "too_deep", "pop_on_empty", "retired", "left_open", "outside_frame",
};

} // namespace

std::string_view gltfx_clip_refusal_name(gltfx_clip_refusal reason) noexcept {
    const auto index = static_cast<std::size_t>(reason);
    if (index >= kClipRefusalNames.size()) {
        return "unknown";
    }
    return kClipRefusalNames[index];
}

} // namespace glintfx
