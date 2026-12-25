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

#include <cstdint>

#include "platform/input/input_step.hpp"
#include "platform/win32/mouse_presence.hpp"
#include "platform/win32/pointer_capture.hpp"
#include "platform/win32/window_message.hpp"

// platform/win32/window_mouse.hpp - WIN-INPUT atom 13. Joins the pointer message (atom 9), the
// capture (atom 10) and the presence (atom 11), and gives the facts to the input step. The window
// procedure answer for each mouse message is set here: the side buttons answer TRUE, the title bar
// and the other NC messages keep the system answer (handle returns false). The system calls
// (SetCapture, ReleaseCapture, TrackMouseEvent) are made directly: the logic is proved by atoms
// 9, 10 and 11, and the messages with a real window are proved in CI.
namespace glintfx::platform {

class window_mouse {
  public:
    explicit window_mouse(input_step &step) noexcept;

    // True when the message is consumed: the answer is in out. False sends the message on to
    // DefWindowProcW (the title bar and the other NC messages, and any message not taken here).
    [[nodiscard]] bool handle(const win32_window_message &message, LRESULT &out,
                              gltfx_time_point now) noexcept;

    // The window lost the focus. Call it AFTER the input step has the focus-lost fact: the held
    // buttons are canceled by that fact, and mouse_left (pointer outside, last button) follows it.
    // Releases the capture if a button was holding it.
    void focus_lost(HWND window, gltfx_time_point now) noexcept;

  private:
    // What one mouse message says about the pointer: the message (its button code and its wheel
    // notches come from it), the client pixel, and the time the message was read.
    struct mouse_reading {
        const win32_window_message &message;
        gltfx_vec2_screen pixel{};
        gltfx_time_point now{};
    };
    void deliver(input_fact_kind kind, gltfx_mouse_button button,
                 const mouse_reading &reading) noexcept;
    // One handler per subject: handle() only chooses among them.
    [[nodiscard]] bool handle_activate(const win32_window_message &message, LRESULT &out) noexcept;
    [[nodiscard]] bool handle_move(const win32_window_message &message, LRESULT &out,
                                   gltfx_time_point now) noexcept;
    [[nodiscard]] bool handle_wheel(const win32_window_message &message, LRESULT &out,
                                    gltfx_time_point now) noexcept;
    [[nodiscard]] bool handle_leave(const win32_window_message &message, LRESULT &out,
                                    gltfx_time_point now) noexcept;
    [[nodiscard]] bool handle_capture_changed(const win32_window_message &message,
                                              gltfx_time_point now) noexcept;
    void enter_if_outside(const win32_window_message &message, gltfx_vec2_screen pixel,
                          gltfx_time_point now) noexcept;
    void deliver_move_if_new(const win32_window_message &message, gltfx_vec2_screen pixel,
                             gltfx_time_point now) noexcept;
    [[nodiscard]] bool handle_button(const win32_window_message &message, LRESULT &out,
                                     gltfx_time_point now) noexcept;
    [[nodiscard]] bool handle_button_up(const win32_window_message &message, LRESULT &out,
                                        gltfx_time_point now) noexcept;

    input_step &m_step;
    pointer_capture m_capture;
    mouse_presence m_presence;
    POINT m_last_point{};
    std::uint32_t m_last_dpi = 96;
};

} // namespace glintfx::platform

#endif // defined(_WIN32)
