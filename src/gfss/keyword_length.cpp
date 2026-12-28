// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/keyword_length.hpp"

#include <string_view>

namespace glintfx::style::detail {
namespace {

using glintfx::style::gltfx_gfss_length_unit;
using glintfx::style::gltfx_gfss_property;
using glintfx::style::gltfx_gfss_value;
using glintfx::style::gltfx_gfss_value_kind;

bool is_border_or_outline_width(gltfx_gfss_property property) noexcept {
    return property == gltfx_gfss_property::border_top_width ||
           property == gltfx_gfss_property::border_right_width ||
           property == gltfx_gfss_property::border_bottom_width ||
           property == gltfx_gfss_property::border_left_width ||
           property == gltfx_gfss_property::outline_width;
}

// CSS Backgrounds 3: thin, medium and thick are 1px, 3px and 5px.
std::optional<double> line_width_magnitude(std::string_view word) noexcept {
    if (word == "thin") {
        return 1.0;
    }
    if (word == "medium") {
        return 3.0;
    }
    if (word == "thick") {
        return 5.0;
    }
    return std::nullopt;
}

gltfx_gfss_value px_length_of(double magnitude) noexcept {
    gltfx_gfss_value value{};
    value.kind = gltfx_gfss_value_kind::length;
    value.length = {magnitude, gltfx_gfss_length_unit::px};
    return value;
}

} // namespace

std::optional<gltfx_gfss_value> keyword_length_for(gltfx_gfss_property property,
                                                   const gltfx_gfss_value &keyword) noexcept {
    if (keyword.kind != gltfx_gfss_value_kind::keyword) {
        return std::nullopt;
    }
    const std::string_view word = keyword.keyword_text;
    if (is_border_or_outline_width(property)) {
        if (const auto magnitude = line_width_magnitude(word)) {
            return px_length_of(*magnitude);
        }
    }
    if (property == gltfx_gfss_property::letter_spacing && word == "normal") {
        return px_length_of(0.0);
    }
    return std::nullopt;
}

} // namespace glintfx::style::detail
