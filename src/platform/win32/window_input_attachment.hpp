// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#if defined(_WIN32)

#include <cstdint>

#include <glintfx/core/err.hpp>

#include "platform/win32/selected_window_adapter.hpp"
#include "platform/win32/window_input.hpp"

namespace glintfx {
struct display_impl;
} // namespace glintfx

namespace glintfx::platform {

// The window input of a window on this system. window_impl takes the type from here.
using selected_window_input = window_input;

// The four functions of atom 7. The Wayland half has the same signatures.
[[nodiscard]] selected_window_input make_window_input(const selected_window_adapter &) noexcept;

// Connects the window to the system's input: the adapter receives the route of the input.
// This does not call window_input::attach: the window is born hidden and open() never shows it,
// so no WM_SETFOCUS can have gone by before the link runs (plan section 3.2, rule 8).
// Returns false only when there is no memory for it; this system never runs out here, so it
// always answers true. The display and the id are for the Wayland side and are not used here.
[[nodiscard]] bool attach_window_input(glintfx::display_impl &, selected_window_adapter &adapter,
                                       selected_window_input &input, std::uint32_t id) noexcept;

// Disconnects the window: the adapter gets the empty route, so the system no longer reaches it.
void detach_window_input(glintfx::display_impl &, selected_window_adapter &adapter) noexcept;

// The number of mouse buttons the system reports, asked at each call.
[[nodiscard]] gltfx_rslt<std::uint32_t> system_mouse_button_count() noexcept;

} // namespace glintfx::platform

#endif // defined(_WIN32)
