// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <span>

#include <glintfx/gfss/property.hpp>
#include <glintfx/gfss/value.hpp>

#include "gfss/value_interp.hpp"

// gfss/value_list_interp.hpp - ANIM-INTERPOLATE IN-3, correction of round 1
// (cto-interp-in3.md, section 8.2). INTERNAL: no promise in include/ until
// the GFSS-API review (W10).
//
// A layer above the pair layer (value_interp.hpp). It receives the WHOLE
// value list of a declaration, not one component, so it can read the marks
// that a component cannot hold (border-image-slice's `fill`), the 1 to 4
// arity of the four-sides properties, and the CSS distribution of those
// components over the four sides. Internal to src/gfss/.

namespace glintfx::style::detail {

// The interpolated list: the four sides (or the single value of a one-value
// contract), then the mark last when both ends carried it. Fixed size and
// no allocation, so a refusal and a result never throw (GL-22).
struct value_list_result {
    std::array<glintfx::style::gltfx_gfss_value, 5> values{};
    std::size_t count = 0;
};

// True when `value` is a list mark of `property` (table of marks, one row:
// border-image-slice with `fill`). Compared with the same exact word match
// that table A uses (keyword_length.cpp).
[[nodiscard]] bool is_list_mark(glintfx::style::gltfx_gfss_property property,
                                const glintfx::style::gltfx_gfss_value &value) noexcept;

[[nodiscard]] std::expected<value_list_result, pair_outcome>
interpolate_value_list(glintfx::style::gltfx_gfss_property property,
                       std::span<const glintfx::style::gltfx_gfss_value> from,
                       std::span<const glintfx::style::gltfx_gfss_value> to, double t) noexcept;

} // namespace glintfx::style::detail
