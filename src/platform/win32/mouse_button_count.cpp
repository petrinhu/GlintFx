// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/mouse_button_count.hpp"

namespace glintfx::platform {

namespace {
constexpr int k_sm_cmousebuttons = 43; // winuser.h: SM_CMOUSEBUTTONS
} // namespace

std::uint32_t mouse_button_count(system_metrics_reader read) noexcept {
    if (read == nullptr) {
        return 0;
    }
    const int count = read(k_sm_cmousebuttons);
    return count < 0 ? 0U : static_cast<std::uint32_t>(count);
}

} // namespace glintfx::platform
