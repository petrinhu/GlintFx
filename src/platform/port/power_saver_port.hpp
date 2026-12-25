// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <concepts>

#include "platform/port/power_saver.hpp"

// platform/port/power_saver_port.hpp - GFX-POWER-SAVER, P2 (D-WP1-0259): the
// compile-time contract a concrete power-saver reader is checked against, in
// each backend's selected_power_saver_adapter.hpp. ONE method, `read()`, const
// and noexcept. It answers "did the system report a request for energy saving"
// and is called fresh at each read of the `power_saver` row. Any failure to read
// is the ordinary answer `unknown`, never an error.
namespace glintfx::platform {

template <typename A>
concept power_saver_adapter_port = requires(const A &adapter) {
    { adapter.read() } noexcept -> std::same_as<gltfx_power_saver>;
};

} // namespace glintfx::platform
