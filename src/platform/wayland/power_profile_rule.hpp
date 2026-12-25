// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <string_view>

#include "platform/port/power_saver.hpp"

// platform/wayland/power_profile_rule.hpp - GFX-POWER-SAVER, P1 (D-WP1-0258).
// PURE rule: the text of /sys/firmware/acpi/platform_profile -> the value.
// Header-only on purpose (D-WP1-0259): no .cpp joins the Containerfile's list.
//
// One trailing newline is accepted (the kernel writes one); nothing else is
// stripped. Exact match only: any other space or byte makes the name unknown.
// `low-power` and `quiet` read on (power-profiles-daemon 0.30 writes `quiet` for
// its power-saver mode when the platform has no `low-power`, D-WP1-0287); the
// four other standard names below read off; `custom`, an empty text and every
// other text read unknown.
namespace glintfx::platform {

[[nodiscard]] inline gltfx_power_saver classify_power_profile(std::string_view text) noexcept {
    if (!text.empty() && text.back() == '\n') {
        text.remove_suffix(1);
    }
    if (text == "low-power" || text == "quiet") {
        return gltfx_power_saver::on;
    }
    if (text == "cool" || text == "balanced" || text == "balanced-performance" ||
        text == "performance") {
        return gltfx_power_saver::off;
    }
    return gltfx_power_saver::unknown;
}

} // namespace glintfx::platform
