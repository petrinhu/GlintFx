// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "platform/port/power_saver_port.hpp"
#include "platform/win32/power_saver_adapter.hpp"

// selected_power_saver_adapter.hpp - GFX-POWER-SAVER, P2 (GL-19). The Win32
// alias of the selected reader, with the same compile-time conformance check
// as the Linux one.
namespace glintfx::platform {

using selected_power_saver_adapter = win32_power_saver_adapter;

static_assert(power_saver_adapter_port<selected_power_saver_adapter>,
              "selected_power_saver_adapter must satisfy power_saver_adapter_port");

} // namespace glintfx::platform
