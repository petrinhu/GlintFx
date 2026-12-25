// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/keys_down_before_focus.hpp"

#if defined(_WIN32)

namespace glintfx::platform {

namespace {

// Virtual keys that stay out of the list: the eight modifiers, and mouse buttons 1, 2, 4, 5, 6.
bool is_excluded(int virtual_key) noexcept {
    switch (virtual_key) {
    case 0x10: // VK_SHIFT
    case 0x11: // VK_CONTROL
    case 0x12: // VK_MENU
    case 0x5B: // VK_LWIN
    case 0x5C: // VK_RWIN
    case 0xA0: // VK_LSHIFT
    case 0xA1: // VK_RSHIFT
    case 0xA2: // VK_LCONTROL
    case 0xA3: // VK_RCONTROL
    case 0xA4: // VK_LMENU
    case 0xA5: // VK_RMENU
    case 0x01: // VK_LBUTTON
    case 0x02: // VK_RBUTTON
    case 0x04: // VK_MBUTTON
    case 0x05: // VK_XBUTTON1
    case 0x06: // VK_XBUTTON2
        return true;
    default:
        return false;
    }
}

bool in_table(int virtual_key) noexcept { return virtual_key > 0 && virtual_key < 256; }

} // namespace

void keys_down_before_focus::read(const key_state_reader &keys) noexcept {
    clear();
    for (int virtual_key = 1; virtual_key < 256; ++virtual_key) {
        if (!is_excluded(virtual_key) && keys.is_down(virtual_key)) {
            m_entries[static_cast<std::size_t>(virtual_key)] = entry{true, false, 0};
        }
    }
}

bool keys_down_before_focus::swallows(const key_message &message) noexcept {
    if (!in_table(message.virtual_key)) {
        return false;
    }
    entry &noted = m_entries[static_cast<std::size_t>(message.virtual_key)];
    if (!noted.noted) {
        return false;
    }
    if (!noted.has_owner) {
        // The first message with this virtual key gives it its owner. A release with no
        // owner is the noted key coming up: it is swallowed, and the note is freed.
        if (message.released) {
            noted = entry{};
            return true;
        }
        noted.has_owner = true;
        noted.owner_native = message.native_code;
        return true;
    }
    if (message.native_code != noted.owner_native) {
        // Another key with the same virtual key (Enter and keypad Enter): delivered.
        return false;
    }
    if (message.released) {
        noted = entry{};
    }
    return true;
}

void keys_down_before_focus::forget_released(const key_state_reader &keys) noexcept {
    for (int virtual_key = 1; virtual_key < 256; ++virtual_key) {
        entry &noted = m_entries[static_cast<std::size_t>(virtual_key)];
        if (noted.noted && !keys.is_down(virtual_key)) {
            noted = entry{};
        }
    }
}

void keys_down_before_focus::clear() noexcept { m_entries = {}; }

} // namespace glintfx::platform

#endif // defined(_WIN32)
