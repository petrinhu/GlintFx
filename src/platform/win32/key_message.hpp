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

#include "platform/win32/window_message.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// platform/win32/key_message.hpp - WIN-INPUT commit 2, atom 4. Reads one
// keyboard window message into a key, a press or release, and a repeat flag.
// The virtual-key map is injected (MapVirtualKeyW in the real path), so every
// rule is tested with a fake keyboard layout.
namespace glintfx::platform {

struct key_message {
    gltfx_physical_key key = gltfx_physical_key::unknown;
    // Scan code (low byte), plus 0x100 when the extended bit (24) is set.
    // With no translation: 0x200 + the virtual key.
    std::uint32_t native_code = 0;
    int virtual_key = 0;
    bool released = false;
    bool repeated = false;
};

// UINT MapVirtualKeyW(UINT code, UINT map_type) in the real path.
using virtual_key_map = UINT (*)(UINT code, UINT map_type);

[[nodiscard]] key_message read_key_message(const win32_window_message &message,
                                           virtual_key_map map_virtual_key) noexcept;

// A fake Control (scan 0x1D, not extended) followed by a right Alt with the
// SAME message time is AltGr: the Control is not a press of its own. `next` is
// the next queued message, or nullptr; this only peeks, it never removes.
[[nodiscard]] bool is_alt_gr_control(const win32_window_message &message, LONG message_time,
                                     const MSG *next) noexcept;

// Keys Windows reports only on release (press and release arrive together).
[[nodiscard]] bool tells_only_the_release(gltfx_physical_key key) noexcept;

// WM_SYSCOMMAND with SC_KEYMENU (Alt alone, F10, Alt+letter): true means the
// route SWALLOWS this command so the game does not stop. Alt+Space (lParam is
// the space character) returns false: the command passes and the system menu opens.
[[nodiscard]] bool swallows_the_menu_command(const win32_window_message &message) noexcept;

} // namespace glintfx::platform

#endif // defined(_WIN32)
