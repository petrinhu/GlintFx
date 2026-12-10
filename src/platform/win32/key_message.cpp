// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/win32/key_message.hpp"

#if defined(_WIN32)

#include "platform/input/scan_code_key_usage.hpp"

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

} // namespace

key_message read_key_message(const win32_window_message &message,
                             virtual_key_map map_virtual_key) noexcept {
    key_message out{};
    const UINT virtual_key = static_cast<UINT>(message.wparam);
    std::uint32_t scan = (static_cast<std::uint32_t>(message.lparam) >> 16) & 0xFFU;
    bool extended = is_extended(message.lparam);
    out.released = is_key_up(message.msg);
    out.repeated = (static_cast<std::uint64_t>(message.lparam) >> 30) & 1U;
    out.virtual_key = static_cast<int>(virtual_key);

    if (scan == 0) {
        // No scan code from the system: find it from the virtual key. The map
        // returns 0xE0xx for an extended key, so the high byte says which.
        const UINT found = map_virtual_key(virtual_key, k_map_vk_to_vsc_ex);
        if (found != 0) {
            scan = found & 0xFFU;
            extended = ((found & 0xFF00U) == 0xE000U) || extended;
        }
    }

    if (scan == 0) {
        out.key = gltfx_physical_key::unknown;
        out.native_code = 0x200U + virtual_key;
        return out;
    }

    out.native_code = scan | (extended ? 0x100U : 0U);
    out.key = scan_code_to_physical(static_cast<std::uint8_t>(scan), extended);

    if (virtual_key == k_input_method_key) {
        // The input-method key hides the real one: look it up from the scan code
        // (extended codes are passed as 0xE0xx), so atoms 5 and 6 ask about the right key.
        const UINT code = extended ? (0xE000U | scan) : scan;
        const UINT real = map_virtual_key(code, k_map_vsc_to_vk_ex);
        if (real != 0) {
            out.virtual_key = static_cast<int>(real);
        }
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

bool opens_the_window_menu(const win32_window_message &message) noexcept {
    if (message.msg != WM_SYSCOMMAND || (message.wparam & 0xFFF0U) != SC_KEYMENU) {
        return false;
    }
    // Alt+Space: lParam is the space character, so the system menu keeps working.
    return message.lparam != static_cast<LPARAM>(' ');
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
