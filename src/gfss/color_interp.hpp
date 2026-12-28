// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/color.hpp>

// gfss/color_interp.hpp - ANIM-INTERPOLATE IN-3 (TODO.md, W9-B; decision
// cto-interp-in3.md, section 1, D1). INTERNAL: the public style facade is
// GFSS-API (W10), so nothing here is installed or promised in include/.
//
// Mixes two gltfx_rgba colours in Oklab with premultiplied alpha, following
// CSS Color 4 section 13 (the default space when a host does not name one).
// Total and non-throwing (GL-22). RGB is never clipped to the gamut, and
// alpha is clamped only at the top (1), never below.

namespace glintfx::style::detail {

[[nodiscard]] gltfx_rgba interpolate_color_oklab(const gltfx_rgba &from, const gltfx_rgba &to,
                                                 double t) noexcept;

} // namespace glintfx::style::detail
