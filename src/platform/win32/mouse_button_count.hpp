// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

namespace glintfx::platform {

// Reads one system metric by its SM_* index. Injected so the test never touches the real system.
using system_metrics_reader = int (*)(int index);

// Number of mouse buttons the system reports now (SM_CMOUSEBUTTONS). Asked every time: the
// caller does not keep a copy, so a device that comes or goes is seen at the next query.
// A missing reader or a negative answer counts as zero buttons.
[[nodiscard]] std::uint32_t mouse_button_count(system_metrics_reader read) noexcept;

} // namespace glintfx::platform
