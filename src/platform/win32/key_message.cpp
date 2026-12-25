// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/key_message.hpp"

#if defined(_WIN32)

#include "platform/input/scan_code_key_usage.hpp"
#include "platform/win32/modifier_virtual_key.hpp"

namespace glintfx::platform {

namespace {

constexpr UINT k_map_vk_to_vsc_ex = 4;    // MAPVK_VK_TO_VSC_EX
constexpr UINT k_map_vsc_to_vk_ex = 3;    // MAPVK_VSC_TO_VK_EX
constexpr UINT k_input_method_key = 0xE5; // VK_PROCESSKEY

bool is_extended(LPARAM lparam) noexcept {
    return ((static_cast<std::uint64_t>(lparam) >> 24) & 1U) != 0;
}

bool is_key_down(UINT msg) noexcept { return msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN; }

bool is_key_up(UINT msg) noexcept { return msg == WM_KEYUP || msg == WM_SYSKEYUP; }

// A scan code and its extended bit, after the zero-scan fallback.
struct resolved_scan {
    std::uint32_t scan = 0;
    bool extended = false;
};

// The navigation keys (arrows, Home, End, Page Up and Down, Insert, Delete). Windows 11 shares
// their scan codes with the keypad, so the map may return them WITHOUT the E0 prefix. Only the
// zero-scan path asks for this: a keypad 4 with its own scan code and no extended bit is the
// keypad.
bool is_navigation_key(UINT virtual_key) noexcept {
    switch (virtual_key) {
    case VK_LEFT:
    case VK_UP:
    case VK_RIGHT:
    case VK_DOWN:
    case VK_HOME:
    case VK_END:
    case VK_PRIOR:
    case VK_NEXT:
    case VK_INSERT:
    case VK_DELETE:
        return true;
    default:
        return false;
    }
}

// Scan code 0 means the system did not send one: the map finds it from the
// virtual key, and returns 0xE0xx for an extended key.
resolved_scan resolve_scan(UINT virtual_key, std::uint32_t scan, bool extended,
                           virtual_key_map map_virtual_key) noexcept {
    if (scan != 0) {
        return resolved_scan{scan, extended};
    }
    const UINT found = map_virtual_key(virtual_key, k_map_vk_to_vsc_ex);
    if (found == 0) {
        return resolved_scan{0, extended};
    }
    const bool found_extended = (found & 0xFF00U) == 0xE000U;
    return resolved_scan{found & 0xFFU,
                         extended || found_extended || is_navigation_key(virtual_key)};
}

// The input-method key (0xE5) hides the real key: the real one is found from the scan code.
UINT real_virtual_key(UINT virtual_key, const resolved_scan &at,
                      virtual_key_map map_virtual_key) noexcept {
    if (virtual_key != k_input_method_key) {
        return virtual_key;
    }
    const UINT code = at.extended ? (0xE000U | at.scan) : at.scan;
    const UINT real = map_virtual_key(code, k_map_vsc_to_vk_ex);
    return real != 0 ? real : virtual_key;
}

} // namespace

key_message read_key_message(const win32_window_message &message,
                             virtual_key_map map_virtual_key) noexcept {
    key_message out{};
    const UINT virtual_key = static_cast<UINT>(message.wparam);
    const auto bits = static_cast<std::uint64_t>(message.lparam);
    out.released = is_key_up(message.msg);
    // The repeat bit (30) is set on every WM_KEYUP too: a repeat exists only on a press.
    out.repeated = is_key_down(message.msg) && ((bits >> 30U) & 1U) != 0;
    out.virtual_key = static_cast<int>(virtual_key);

    const auto scan_from_message = static_cast<std::uint32_t>((bits >> 16U) & 0xFFU);
    const bool extended_from_message = ((bits >> 24U) & 1U) != 0;
    const resolved_scan at =
        resolve_scan(virtual_key, scan_from_message, extended_from_message, map_virtual_key);
    if (at.scan == 0) {
        out.key = gltfx_physical_key::unknown;
        out.native_code = 0x200U + virtual_key;
        return out;
    }

    out.native_code = at.scan | (at.extended ? 0x100U : 0U);
    out.key = scan_code_to_physical(static_cast<std::uint8_t>(at.scan), at.extended);
    out.virtual_key = static_cast<int>(real_virtual_key(virtual_key, at, map_virtual_key));
    // A modifier carries the constant of ITS side (VK_LSHIFT, VK_RSHIFT...), not the generic one:
    // atoms 5 and 6 ask the system about this key, and a generic code asks about the wrong one.
    if (const int side = virtual_key_of(out.key); side != 0) {
        out.virtual_key = side;
    }
    return out;
}

bool is_alt_gr_control(const win32_window_message &message, LONG message_time,
                       const MSG *next) noexcept {
    if (!is_key_down(message.msg) || next == nullptr) {
        return false;
    }
    const bool fake_control_key = message.wparam == VK_CONTROL || message.wparam == VK_LCONTROL;
    if (!fake_control_key || is_extended(message.lparam)) {
        return false;
    }
    const bool right_alt_next =
        is_key_down(next->message) && next->wParam == VK_MENU && is_extended(next->lParam);
    return right_alt_next && static_cast<LONG>(next->time) == message_time;
}

bool tells_only_the_release(gltfx_physical_key key) noexcept {
    return key == gltfx_physical_key::print_screen_key || key == gltfx_physical_key::language_1 ||
           key == gltfx_physical_key::language_2;
}

bool swallows_the_menu_command(const win32_window_message &message) noexcept {
    if (message.msg != WM_SYSCOMMAND || (message.wparam & 0xFFF0U) != SC_KEYMENU) {
        return false;
    }
    // Alt+Space: lParam is the space character, so the command is NOT swallowed.
    return message.lparam != static_cast<LPARAM>(' ');
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
