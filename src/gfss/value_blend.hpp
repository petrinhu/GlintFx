// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <expected>

#include <glintfx/gfss/value.hpp>

// gfss/value_blend.hpp - ANIM-INTERPOLATE IN-2 (TODO.md, W9-B,
// GODS_LAWS.md GL-17/GL-19/GL-22/GL-28): interpolation of two scalar
// gfss values that already carry the same nature and the same unit.
// Internal to src/gfss/ on purpose: the public surface of the style
// track is GFSS-API (W10), not this slice.
//
// Two rules, each proved by tests/gfss_value_blend_test.cpp:
//   1. Same nature and same unit, or a named refusal. A length unit
//      against another length unit (px and em) and an angle unit against
//      another (deg and rad) are refused, never interpolated. CSS
//      interpolates the COMPUTED value, and there is no resolver yet
//      (GFSS-RESOLVE), so this slice cannot produce one.
//   2. The magnitude goes through gltfx_lerp, never a + t * (b - a),
//      which loses the exact far end (measured in core/interpolate.hpp).
//
// Keyword and integer are refused as not_scalar: keyword belongs to the
// discrete class (IN-1), and integer is not part of this slice.

namespace glintfx::style::detail {

enum class value_blend_error : std::uint8_t {
    mixed_natures,
    mixed_units,
    not_scalar,
};

// Returns the interpolated value (same nature, same unit as `from`), or
// the named reason it was refused. Total: never throws, never undefined.
[[nodiscard]] std::expected<gltfx_gfss_value, value_blend_error>
interpolate_scalar_value(const gltfx_gfss_value &from, const gltfx_gfss_value &to,
                         double t) noexcept;

} // namespace glintfx::style::detail
