// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/oklab.hpp"

#include <cmath>

namespace glintfx::style::detail {

// Bjorn Ottosson's linear sRGB -> LMS -> cube root -> Lab matrices, as
// published on his page (see oklab.hpp for the link).
oklab_triplet linear_srgb_to_oklab(const linear_srgb_triplet &rgb) noexcept {
    const double l = 0.4122214708 * rgb.red + 0.5363325363 * rgb.green + 0.0514459929 * rgb.blue;
    const double m = 0.2119034982 * rgb.red + 0.6806995451 * rgb.green + 0.1073969566 * rgb.blue;
    const double s = 0.0883024619 * rgb.red + 0.2817188376 * rgb.green + 0.6299787005 * rgb.blue;

    // std::cbrt handles a negative radicand (cbrt(-x) == -cbrt(x)), and
    // l/m/s go negative for a colour outside the sRGB gamut. Never
    // std::pow(x, 1.0 / 3.0), which is undefined for a negative base.
    const double l_root = std::cbrt(l);
    const double m_root = std::cbrt(m);
    const double s_root = std::cbrt(s);

    return oklab_triplet{
        .lightness = 0.2104542553 * l_root + 0.7936177850 * m_root - 0.0040720468 * s_root,
        .a = 1.9779984951 * l_root - 2.4285922050 * m_root + 0.4505937099 * s_root,
        .b = 0.0259040371 * l_root + 0.7827717662 * m_root - 0.8086757660 * s_root,
    };
}

linear_srgb_triplet oklab_to_linear_srgb(const oklab_triplet &lab) noexcept {
    const double l_root = lab.lightness + 0.3963377774 * lab.a + 0.2158037573 * lab.b;
    const double m_root = lab.lightness - 0.1055613458 * lab.a - 0.0638541728 * lab.b;
    const double s_root = lab.lightness - 0.0894841775 * lab.a - 1.2914855480 * lab.b;

    const double l = l_root * l_root * l_root;
    const double m = m_root * m_root * m_root;
    const double s = s_root * s_root * s_root;

    return linear_srgb_triplet{
        .red = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
        .green = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
        .blue = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s,
    };
}

} // namespace glintfx::style::detail
