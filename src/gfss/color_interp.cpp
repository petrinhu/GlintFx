// SPDX-License-Identifier: AGPL-3.0-or-later
#include "gfss/color_interp.hpp"

// RED STAGE STUB (GL-20): returns one fixed grey for every input, which is
// neither end, neither zero nor any oracle value, so each row of
// gfss_color_interp_test fails on its own line.
namespace glintfx::style::detail {

gltfx_rgba interpolate_color_oklab(const gltfx_rgba & /*from*/, const gltfx_rgba & /*to*/,
                                   double /*t*/) noexcept {
    return gltfx_rgba{0.5F, 0.5F, 0.5F, 0.5F};
}

} // namespace glintfx::style::detail
