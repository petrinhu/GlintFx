// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "platform/input/input_step.hpp"
#include "platform/win32/window_keyboard.hpp"
#include "platform/win32/window_message.hpp"
#include "platform/win32/window_mouse.hpp"

// platform/win32/window_input.hpp - WIN-INPUT atom 8. One window's input: it owns the input
// step, hands its route to the window adapter, and decides what the system gets back.
// Not copyable: the keyboard holds a reference to the step it owns.
namespace glintfx::platform {

class window_input {
  public:
    explicit window_input(keyboard_sources sources) noexcept;
    window_input(const window_input &) = delete;
    window_input &operator=(const window_input &) = delete;

    // The route to hand to win32_window_adapter::set_input_route. It points back to this object,
    // which must outlive the route (the adapter clears the route in close()).
    [[nodiscard]] win32_input_route route() noexcept;

    // For a route set AFTER the window already has focus: WM_SETFOCUS went by before the route
    // existed, so this delivers the focus gain now, once. `hwnd` is the window the route belongs
    // to.
    void attach(HWND hwnd, gltfx_time_point now) noexcept;

    // Closes the step of this window: recovers the silent releases, then closes the step.
    void close_step(gltfx_time_point now) noexcept;

    [[nodiscard]] const input_step &step() const noexcept { return m_step; }

  private:
    static bool route_handle(void *context, const win32_window_message &message,
                             LRESULT &out_result) noexcept;

    input_step m_step;
    window_keyboard m_keyboard;
    window_mouse m_mouse;
    bool m_has_focus = false;
};

} // namespace glintfx::platform

#endif // defined(_WIN32)
