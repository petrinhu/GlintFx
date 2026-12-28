// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "platform/port/power_saver_port.hpp"
#include "platform/wayland/power_saver_adapter.hpp"

// selected_power_saver_adapter.hpp - GFX-POWER-SAVER, P2 (GL-19). The alias
// that selects the Linux reader at compile time, plus the conformance check: a
// drift of the adapter from the port breaks the build here.
namespace glintfx::platform {

using selected_power_saver_adapter = wayland_power_saver_adapter;

static_assert(power_saver_adapter_port<selected_power_saver_adapter>,
              "selected_power_saver_adapter must satisfy power_saver_adapter_port");

} // namespace glintfx::platform
