// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>

#include "platform/port/power_saver.hpp"
#include "platform/win32/power_saver_status_rule.hpp"

// platform/win32/power_saver_adapter.hpp - GFX-POWER-SAVER, P2 (D-WP1-0258,
// D-WP1-0259). The Windows reader: GetSystemPowerStatus and its
// SystemStatusFlag byte, folded by the pure rule. Header-only, like its
// siblings (the Containerfile lists only Linux units).
namespace glintfx::platform {

class win32_power_saver_adapter {
  public:
    // Fresh at every call. A failed call reads unknown; never an error.
    [[nodiscard]] gltfx_power_saver read() const noexcept {
        SYSTEM_POWER_STATUS status{};
        const bool ok = GetSystemPowerStatus(&status) != 0;
        return classify_power_saver_status(ok, static_cast<std::uint8_t>(status.SystemStatusFlag));
    }
};

} // namespace glintfx::platform
