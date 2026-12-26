// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <expected>

#include <glintfx/core/color.hpp>
#include <glintfx/gfss/property.hpp>
#include <glintfx/gfss/value.hpp>

// gfss/value_interp.hpp - ANIM-INTERPOLATE IN-3 (TODO.md, W9-B; decision
// cto-interp-in3.md, section 2). INTERNAL: no promise in include/ until
// the GFSS-API review (W10).
//
// A classification layer above value_blend (IN-2, unchanged). For each
// pair (from, to) of a property, it answers one of THREE named results:
// interpolable, discrete by the standard, or refused and pending a
// resolver we do not have yet. Discrete is not an error.

namespace glintfx::style::detail {

enum class pair_verdict : std::uint8_t {
    interpolable,
    discrete,
    refused_pending,
};

enum class pair_reason : std::uint8_t {
    none,
    mixed_units,
    length_against_percentage,
    mixed_natures,
    current_color,
    needs_value_list,
    outside_arity,
    not_a_color_property,
};

struct pair_outcome {
    pair_verdict verdict = pair_verdict::refused_pending;
    pair_reason reason = pair_reason::none;
};

// One colour end of a pair: either a resolved colour, or the currentColor
// keyword (which only GFSS-INHERIT can resolve).
struct color_endpoint {
    bool is_current_color = false;
    gltfx_rgba value{};
};

[[nodiscard]] pair_outcome classify_value_pair(gltfx_gfss_property property,
                                               const gltfx_gfss_value &from,
                                               const gltfx_gfss_value &to) noexcept;

[[nodiscard]] std::expected<gltfx_gfss_value, pair_outcome>
interpolate_value(gltfx_gfss_property property, const gltfx_gfss_value &from,
                  const gltfx_gfss_value &to, double t) noexcept;

[[nodiscard]] std::expected<gltfx_rgba, pair_outcome>
interpolate_color_value(const color_endpoint &from, const color_endpoint &to, double t) noexcept;

// Same as interpolate_color_value, but first asks the property: a property
// whose contract is not a colour is refused (not_a_color_property).
[[nodiscard]] std::expected<gltfx_rgba, pair_outcome>
interpolate_color_property(gltfx_gfss_property property, const color_endpoint &from,
                           const color_endpoint &to, double t) noexcept;

} // namespace glintfx::style::detail
