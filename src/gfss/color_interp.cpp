// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/color_interp.hpp"

#include <algorithm>

#include <glintfx/core/interpolate.hpp>

#include "gfss/oklab.hpp"

// ANIM-INTERPOLATE IN-3 (cto-interp-in3.md, section 1, D1). Sources: CSS
// Color 4 section 13 (interpolation space, premultiplication, alpha zero)
// and section 14.1 (out-of-gamut values are kept in intermediate maths),
// https://www.w3.org/TR/css-color-4/#interpolation. Oklab itself:
// https://bottosson.github.io/posts/oklab/.
namespace glintfx::style::detail {
namespace {

// The linear light of `c` in Oklab, multiplied by its own alpha. That is
// the premultiplication of CSS Color 4 section 13.3, done only for the
// duration of the mix.
oklab_triplet premultiplied_oklab(const gltfx_rgba &c) noexcept {
    const oklab_triplet lab = linear_srgb_to_oklab(linear_srgb_triplet{
        static_cast<double>(c.red), static_cast<double>(c.green), static_cast<double>(c.blue)});
    const double alpha = static_cast<double>(c.alpha);
    return oklab_triplet{lab.lightness * alpha, lab.a * alpha, lab.b * alpha};
}

// Each component through gltfx_lerp, never a + t * (b - a): the far end is
// exact (core/interpolate.hpp).
oklab_triplet mix_oklab(const oklab_triplet &from, const oklab_triplet &to, double t) noexcept {
    return oklab_triplet{gltfx_lerp(from.lightness, to.lightness, t), gltfx_lerp(from.a, to.a, t),
                         gltfx_lerp(from.b, to.b, t)};
}

// Undoes the premultiplication. A zero or negative alpha has no colour to
// recover, so it gives the transparent black `transparent` already is.
gltfx_rgba unpremultiplied_rgba(const oklab_triplet &premultiplied, double alpha) noexcept {
    if (alpha <= 0.0) {
        return gltfx_rgba{0.0F, 0.0F, 0.0F, 0.0F};
    }
    const oklab_triplet lab{premultiplied.lightness / alpha, premultiplied.a / alpha,
                            premultiplied.b / alpha};
    const linear_srgb_triplet rgb = oklab_to_linear_srgb(lab);
    return gltfx_rgba{static_cast<float>(rgb.red), static_cast<float>(rgb.green),
                      static_cast<float>(rgb.blue), static_cast<float>(std::min(alpha, 1.0))};
}

} // namespace

gltfx_rgba interpolate_color_oklab(const gltfx_rgba &from, const gltfx_rgba &to,
                                   double t) noexcept {
    // The ends are returned as they are, so the arithmetic never touches
    // them (D1 item 1): the Oklab round trip is not exact in floating point.
    if (t == 0.0) {
        return from;
    }
    if (t == 1.0) {
        return to;
    }
    const double alpha =
        gltfx_lerp(static_cast<double>(from.alpha), static_cast<double>(to.alpha), t);
    const oklab_triplet mixed = mix_oklab(premultiplied_oklab(from), premultiplied_oklab(to), t);
    return unpremultiplied_rgba(mixed, alpha);
}

} // namespace glintfx::style::detail
