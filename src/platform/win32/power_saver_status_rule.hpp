// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "platform/port/power_saver.hpp"

// platform/win32/power_saver_status_rule.hpp - GFX-POWER-SAVER, P1 (D-WP1-0258).
// PURE rule: the outcome of GetSystemPowerStatus and its SystemStatusFlag byte
// -> the value. Header-only on purpose (D-WP1-0259).
//
// SystemStatusFlag: 0 = battery saver off, 1 = battery saver on; any other value
// is not documented and reads unknown. A failed call reads unknown.
namespace glintfx::platform {

[[nodiscard]] inline gltfx_power_saver
classify_power_saver_status(bool call_succeeded, std::uint8_t battery_saver_flag) noexcept {
    if (!call_succeeded) {
        return gltfx_power_saver::unknown;
    }
    if (battery_saver_flag == 0) {
        return gltfx_power_saver::off;
    }
    if (battery_saver_flag == 1) {
        return gltfx_power_saver::on;
    }
    return gltfx_power_saver::unknown;
}

} // namespace glintfx::platform
