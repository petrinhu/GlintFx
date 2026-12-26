// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

// gfss/oklab.hpp - the Oklab <-> linear sRGB conversion, one copy for the
// whole style track (ANIM-INTERPOLATE IN-3, cto-interp-in3.md section 4,
// criterion 1). Used by the colour parser (OKLCh) and by the colour
// interpolation (colour_interp.cpp). Internal to src/gfss/, not a promise
// of the public API. The coefficients are Bjorn Ottosson's published
// matrices (https://bottosson.github.io/posts/oklab/); no other file may
// repeat them.

namespace glintfx::style::detail {

struct linear_srgb_triplet {
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;
};

struct oklab_triplet {
    double lightness = 0.0;
    double a = 0.0;
    double b = 0.0;
};

// Total: an out-of-gamut input (negative LMS) is converted without
// clamping, because std::cbrt accepts a negative radicand.
[[nodiscard]] oklab_triplet linear_srgb_to_oklab(const linear_srgb_triplet &rgb) noexcept;

[[nodiscard]] linear_srgb_triplet oklab_to_linear_srgb(const oklab_triplet &lab) noexcept;

} // namespace glintfx::style::detail
