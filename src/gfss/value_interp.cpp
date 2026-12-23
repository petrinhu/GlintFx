// SPDX-License-Identifier: AGPL-3.0-or-later
#include "gfss/value_interp.hpp"

// RED STAGE STUB (GL-20): claims every pair is interpolable and returns a
// fixed value. Every verdict row of gfss_value_interp_test must fail on its
// own line, and the mixed-nature sweep (P9) must catch the lie.
namespace glintfx::style::detail {

pair_outcome classify_value_pair(gltfx_gfss_property /*property*/,
                                 const gltfx_gfss_value & /*from*/,
                                 const gltfx_gfss_value & /*to*/) noexcept {
    return pair_outcome{pair_verdict::interpolable, pair_reason::none};
}

std::expected<gltfx_gfss_value, pair_outcome> interpolate_value(gltfx_gfss_property /*property*/,
                                                                const gltfx_gfss_value &from,
                                                                const gltfx_gfss_value & /*to*/,
                                                                double /*t*/) noexcept {
    return from;
}

std::expected<gltfx_rgba, pair_outcome> interpolate_color_value(const color_endpoint & /*from*/,
                                                                const color_endpoint & /*to*/,
                                                                double /*t*/) noexcept {
    return gltfx_rgba{0.5F, 0.5F, 0.5F, 0.5F};
}

} // namespace glintfx::style::detail
