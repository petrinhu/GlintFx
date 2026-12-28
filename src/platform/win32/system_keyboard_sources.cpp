// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/system_keyboard_sources.hpp"

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "platform/win32/key_state_reader.hpp"

namespace glintfx::platform {

namespace {

UINT system_map_virtual_key(UINT code, UINT map_type) noexcept {
    return ::MapVirtualKeyW(code, map_type);
}

// Only the key messages: a peek of every message would also see the mouse ones, which are not
// this window's keys. PM_NOREMOVE leaves the message in the queue for the normal dispatch.
bool system_next_key_message(HWND hwnd, MSG &out) noexcept {
    return ::PeekMessageW(&out, hwnd, WM_KEYFIRST, WM_KEYLAST, PM_NOREMOVE) != FALSE;
}

LONG system_message_time() noexcept { return ::GetMessageTime(); }

} // namespace

keyboard_sources system_keyboard_sources() noexcept {
    keyboard_sources sources;
    sources.keys = system_key_state_reader();
    sources.map = &system_map_virtual_key;
    sources.next_key_message = &system_next_key_message;
    sources.message_time = &system_message_time;
    return sources;
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
