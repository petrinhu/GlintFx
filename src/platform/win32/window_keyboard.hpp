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
#include "platform/win32/key_message.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/keys_down_before_focus.hpp"
#include "platform/win32/missed_key_release.hpp"
#include "platform/win32/window_message.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// platform/win32/window_keyboard.hpp - WIN-INPUT atom 7. Joins the key reader (atom 4), the
// focus-down rule (atom 5) and the missed release (atom 6), and gives the facts to the input step.
// Facts follow the rules of the keyboard: a release with no delivered press is no fact; the fake
// Control of AltGr is no press; the print-screen and language keys report only the release.
namespace glintfx::platform {

struct keyboard_sources {
    key_state_reader keys;
    virtual_key_map map = nullptr;
    // Peeks the next queued message without removing it; false when the queue is empty.
    bool (*next_key_message)(HWND, MSG &out) noexcept = nullptr;
    LONG (*message_time)() noexcept = nullptr;
};

class window_keyboard {
  public:
    window_keyboard(input_step &step, const keyboard_sources &sources) noexcept;

    // True when the message is consumed (the window procedure answers 0). False sends the
    // message on to DefWindowProcW: the system keys (WM_SYSKEY*, for Alt+F4 and Alt+Tab) and any
    // message this layer does not take.
    [[nodiscard]] bool handle(const win32_window_message &message, gltfx_time_point now) noexcept;

    // Recovers the releases of silent keys the system already reports up. Called before the
    // input step closes.
    void before_step_close(gltfx_time_point now) noexcept;

  private:
    [[nodiscard]] bool handle_key(const win32_window_message &message,
                                  gltfx_time_point now) noexcept;
    void deliver(input_fact_kind kind, key_slot slot, gltfx_time_point now) noexcept;
    void deliver_recovered(missed_key_scope scope, gltfx_time_point now) noexcept;

    input_step &m_step;
    keyboard_sources m_sources;
    keys_down_before_focus m_noted;
    missed_key_release m_missed;
};

} // namespace glintfx::platform

#endif // defined(_WIN32)
