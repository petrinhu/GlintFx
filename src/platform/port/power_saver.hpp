// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// platform/port/power_saver.hpp - GFX-POWER-SAVER, the VALUE TYPE "did the
// operating system report that the user asked for energy saving"
// (docs/reviews/auditoria-api-gfx-power-saver.md, D-WP1-0256).
//
// Not public: the public face is the integer of the `power_saver` option row
// (id 9). The numbers below are that row's DATA contract (a consumer's saved
// settings file stores them), spelled out and never renumbered: unknown = 0,
// off = 1, on = 2. The public constants k_gltfx_power_saver_* carry the same
// three numbers and are tied to these with a static_assert at the conversion.
namespace glintfx::platform {

enum class gltfx_power_saver : std::uint8_t {
    unknown = 0,
    off = 1,
    on = 2,
};

} // namespace glintfx::platform
