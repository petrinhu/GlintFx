// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/err.hpp>

#include "platform/wayland/seat_input.hpp"
#include "platform/wayland/selected_window_adapter.hpp"
#include "platform/wayland/window_fact_delivery.hpp"
#include "platform/wayland/window_input.hpp"

namespace glintfx {
struct display_impl;
} // namespace glintfx

namespace glintfx::platform {

// The window input of a window on this system. window_impl takes the type from here, as the
// Windows half does.
using selected_window_input = wayland_window_input;

// Atom 7, Wayland half. The four functions have the same names as the Windows half; the first
// argument differs, because the seat and the fact delivery are what this system attaches to.

// Builds the window's input by value, straight into the member of window_impl (the type does not
// move).
[[nodiscard]] selected_window_input
make_window_input(const selected_window_adapter &adapter) noexcept;

// What the seat needs to link one window: its adapter (the surface comes from it), its input, and
// its roster id.
struct window_attachment {
    selected_window_adapter &adapter;
    selected_window_input &input;
    std::uint32_t id{};
};

// Links the window to the seat under the attachment's id (the roster id) and gives it the repeat
// rate the seat announced last. Returns false only when the seat cannot take another window (no
// memory).
[[nodiscard]] bool attach_window_input(seat_input &seats, const window_fact_delivery &delivery,
                                       const window_attachment &attachment) noexcept;

// Unlinks the window. Must run before the window's surface is destroyed.
void detach_window_input(seat_input &seats, const selected_window_adapter &adapter) noexcept;

// The same two, taking the display the window belongs to: the display holds the seat and the fact
// delivery (display_impl, Wayland: connection, roster, delivery, backend). These are the forms the
// window facade calls; they only forward to the two above.
[[nodiscard]] bool attach_window_input(glintfx::display_impl &display,
                                       selected_window_adapter &adapter,
                                       selected_window_input &input, std::uint32_t id) noexcept;
void detach_window_input(glintfx::display_impl &display,
                         const selected_window_adapter &adapter) noexcept;

// Wayland has no way to ask the seat for its button count: the answer is a refusal, never zero.
[[nodiscard]] gltfx_rslt<std::uint32_t> system_mouse_button_count() noexcept;

} // namespace glintfx::platform
