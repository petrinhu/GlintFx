// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <optional>

#include <glintfx/gfss/property.hpp>
#include <glintfx/gfss/value.hpp>

// gfss/keyword_length.hpp - table A of ANIM-INTERPOLATE IN-3
// (cto-interp-in3.md, section 2 A): the keywords that stand for a length
// and so interpolate. thin, medium and thick are 1px, 3px and 5px for the
// four border-*-width and outline-width (CSS Backgrounds 3, <line-width>);
// normal is 0px for letter-spacing (CSS Text 3). Internal to src/gfss/.
// The same table must serve the future GFSS-RESOLVE, never a copy of it.

namespace glintfx::style::detail {

// The length a keyword stands for in `property`, or nullopt when the
// keyword is not one of table A's words there. Total and non-throwing.
[[nodiscard]] std::optional<glintfx::style::gltfx_gfss_value>
keyword_length_for(glintfx::style::gltfx_gfss_property property,
                   const glintfx::style::gltfx_gfss_value &keyword) noexcept;

} // namespace glintfx::style::detail
