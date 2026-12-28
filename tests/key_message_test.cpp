// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/key_message.hpp"
#include "platform/win32/window_message.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// key_message_test.cpp - WIN-INPUT commit 2, atom 4 (P, pure). The virtual-key
// map is injected, so every case runs with a fake keyboard layout and no system call.

namespace {

using glintfx::platform::key_message;
using glintfx::platform::win32_window_message;

// Zero scan code: the map resolves 'A' (0x41) to scan 0x1E, and only that way.
UINT fake_vk_to_vsc(UINT code, UINT map_type) noexcept {
    if (code == 0x41 && map_type == MAPVK_VK_TO_VSC_EX) {
        return 0x1E;
    }
    return 0;
}

// Input-method key (VK_PROCESSKEY, 0xE5): the real key is found from its scan code.
UINT fake_vsc_to_vk(UINT code, UINT map_type) noexcept {
    if (code == 0x1E && map_type == MAPVK_VSC_TO_VK_EX) {
        return 0x41;
    }
    return 0;
}

// lParam of a key message: scan code in bits 16-23, extended in bit 24,
// previous-state (repeat) in bit 30, transition in bit 31.
LPARAM key_lparam(UINT scan, bool extended, bool repeat) {
    std::uint64_t bits = static_cast<std::uint64_t>(scan) << 16U;
    if (extended) {
        bits |= std::uint64_t{1} << 24U;
    }
    if (repeat) {
        bits |= std::uint64_t{1} << 30U;
    }
    return static_cast<LPARAM>(bits);
}

win32_window_message keydown(UINT msg, WPARAM vk, LPARAM lparam) {
    return win32_window_message{nullptr, msg, vk, lparam, 96};
}

} // namespace

GLINTFX_TEST(key_down_is_a_press_and_key_up_is_a_release) {
    const key_message down = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, false)), &fake_vk_to_vsc);
    GLINTFX_CHECK(!down.released);
    GLINTFX_CHECK(down.key == glintfx::gltfx_physical_key::letter_a);

    const key_message up = glintfx::platform::read_key_message(
        keydown(WM_KEYUP, 0x41, key_lparam(0x1E, false, false)), &fake_vk_to_vsc);
    GLINTFX_CHECK(up.released);
}

GLINTFX_TEST(the_repeat_bit_marks_a_repeat_and_is_not_a_press_of_its_own) {
    const key_message again = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, true)), &fake_vk_to_vsc);
    GLINTFX_CHECK(again.repeated);
    GLINTFX_CHECK(!again.released);
}

GLINTFX_TEST(a_zero_scan_code_is_translated_from_the_virtual_key) {
    const key_message translated = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, 0x41, key_lparam(0, false, false)), &fake_vk_to_vsc);
    GLINTFX_CHECK(translated.key == glintfx::gltfx_physical_key::letter_a);
}

GLINTFX_TEST(an_input_method_key_gets_the_real_virtual_key_from_its_scan_code) {
    const key_message method = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, 0xE5, key_lparam(0x1E, false, false)), &fake_vsc_to_vk);
    GLINTFX_CHECK_EQ(method.virtual_key, 0x41);
}

GLINTFX_TEST(an_extended_key_keeps_the_extended_bit_in_its_native_code) {
    const key_message arrow = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, 0x25, key_lparam(0x4B, true, false)), &fake_vk_to_vsc);
    GLINTFX_CHECK((arrow.native_code & 0x100) != 0);
    GLINTFX_CHECK((arrow.native_code & 0xFF) == 0x4B);
}

GLINTFX_TEST(print_screen_and_the_language_keys_tell_only_the_release) {
    using glintfx::gltfx_physical_key;
    using glintfx::platform::tells_only_the_release;
    GLINTFX_CHECK(tells_only_the_release(gltfx_physical_key::print_screen_key));
    GLINTFX_CHECK(tells_only_the_release(gltfx_physical_key::language_1));
    GLINTFX_CHECK(tells_only_the_release(gltfx_physical_key::language_2));
    GLINTFX_CHECK(!tells_only_the_release(gltfx_physical_key::letter_a));
}

GLINTFX_TEST(alt_alone_menu_command_is_swallowed) {
    const win32_window_message alt_menu{nullptr, WM_SYSCOMMAND, SC_KEYMENU, 0, 96};
    GLINTFX_CHECK(glintfx::platform::swallows_the_menu_command(alt_menu));
}

GLINTFX_TEST(alt_space_menu_command_is_not_swallowed) {
    // lParam is the space character: the route lets this one through.
    const win32_window_message alt_space{nullptr, WM_SYSCOMMAND, SC_KEYMENU,
                                         static_cast<LPARAM>(' '), 96};
    GLINTFX_CHECK(!glintfx::platform::swallows_the_menu_command(alt_space));
}

GLINTFX_TEST(alt_gr_does_not_press_left_control) {
    // A fake left Control (scan 0x1D, not extended) followed by the right Alt
    // at the same instant is AltGr: the Control must not be a press.
    const win32_window_message fake_control =
        keydown(WM_KEYDOWN, VK_CONTROL, key_lparam(0x1D, false, false));
    MSG right_alt{};
    right_alt.message = WM_SYSKEYDOWN;
    right_alt.wParam = VK_MENU;
    right_alt.lParam = key_lparam(0x38, true, false);
    right_alt.time = 5000;
    GLINTFX_CHECK(glintfx::platform::is_alt_gr_control(fake_control, 5000, &right_alt));
}

GLINTFX_TEST(a_real_left_control_before_right_alt_is_delivered) {
    // The same pair at DIFFERENT instants is two real keys, not AltGr.
    const win32_window_message left_control =
        keydown(WM_KEYDOWN, VK_CONTROL, key_lparam(0x1D, false, false));
    MSG right_alt{};
    right_alt.message = WM_SYSKEYDOWN;
    right_alt.wParam = VK_MENU;
    right_alt.lParam = key_lparam(0x38, true, false);
    right_alt.time = 5001;
    GLINTFX_CHECK(!glintfx::platform::is_alt_gr_control(left_control, 5000, &right_alt));
}

GLINTFX_TEST(the_right_shift_asks_for_the_right_shift) {
    // WIN-INPUT §1.2 atom 4: a modifier carries the constant of ITS side, not the
    // generic VK_SHIFT, so atoms 5 and 6 ask the system about the right key.
    const key_message right = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, VK_SHIFT, key_lparam(0x36, false, false)), &fake_vk_to_vsc);
    GLINTFX_CHECK(right.key == glintfx::gltfx_physical_key::right_shift);
    GLINTFX_CHECK_EQ(right.virtual_key, 0xA1);
}

GLINTFX_TEST(a_release_is_never_a_repeat) {
    // The repeat bit (30) is set on every WM_KEYUP: it means a repeat only on a press.
    const key_message up = glintfx::platform::read_key_message(
        keydown(WM_KEYUP, 0x41, key_lparam(0x1E, false, true)), &fake_vk_to_vsc);
    GLINTFX_CHECK(up.released);
    GLINTFX_CHECK(!up.repeated);
}

static UINT fake_arrow_map(UINT code, UINT map_type) noexcept {
    // The zero scan code of the left arrow: MAPVK_VK_TO_VSC_EX gives the extended 0xE04B.
    if (code == VK_LEFT && map_type == 4) {
        return 0xE04B;
    }
    return 0;
}

static UINT no_map(UINT, UINT) noexcept { return 0; }

GLINTFX_TEST(an_arrow_with_a_zero_scan_code_is_the_arrow_and_not_the_keypad) {
    const key_message arrow = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, VK_LEFT, key_lparam(0, false, false)), &fake_arrow_map);
    GLINTFX_CHECK(arrow.key == glintfx::gltfx_physical_key::arrow_left);
}

// Windows 11 (report: github.com/PinWright/pinwright-ue/issues/485): the navigation group shares
// its scan codes with the keypad, so MAPVK_VK_TO_VSC_EX gives the scan WITHOUT the E0 prefix. The
// product must take these ten virtual keys as extended whatever the map says.
namespace {
struct navigation_row {
    UINT virtual_key{0};
    UINT scan{0};
    glintfx::gltfx_physical_key key{};
};
} // namespace

constexpr navigation_row k_navigation_rows[] = {
    {VK_LEFT, 0x4B, glintfx::gltfx_physical_key::arrow_left},
    {VK_UP, 0x48, glintfx::gltfx_physical_key::arrow_up},
    {VK_RIGHT, 0x4D, glintfx::gltfx_physical_key::arrow_right},
    {VK_DOWN, 0x50, glintfx::gltfx_physical_key::arrow_down},
    {VK_HOME, 0x47, glintfx::gltfx_physical_key::home_key},
    {VK_END, 0x4F, glintfx::gltfx_physical_key::end_key},
    {VK_PRIOR, 0x49, glintfx::gltfx_physical_key::page_up_key},
    {VK_NEXT, 0x51, glintfx::gltfx_physical_key::page_down_key},
    {VK_INSERT, 0x52, glintfx::gltfx_physical_key::insert_key},
    {VK_DELETE, 0x53, glintfx::gltfx_physical_key::delete_key},
};

static UINT navigation_without_prefix_map(UINT code, UINT map_type) noexcept {
    if (map_type != 4) {
        return 0;
    }
    for (const navigation_row &row : k_navigation_rows) {
        if (code == row.virtual_key) {
            return row.scan;
        }
    }
    return 0;
}

GLINTFX_TEST(
    a_navigation_key_with_a_zero_scan_code_is_extended_even_when_the_map_drops_the_prefix) {
    for (const navigation_row &row : k_navigation_rows) {
        const key_message translated = glintfx::platform::read_key_message(
            keydown(WM_KEYDOWN, row.virtual_key, key_lparam(0, false, false)),
            &navigation_without_prefix_map);
        GLINTFX_CHECK(translated.key == row.key);
    }
}

GLINTFX_TEST(a_keypad_four_with_a_scan_code_stays_the_keypad_when_it_says_left) {
    // NumLock off: the keypad 4 sends VK_LEFT with scan 0x4B and no extended bit. That is the
    // keypad, not the arrow, and only a zero scan code is translated.
    const key_message keypad = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, VK_LEFT, key_lparam(0x4B, false, false)),
        &navigation_without_prefix_map);
    GLINTFX_CHECK(keypad.key == glintfx::gltfx_physical_key::keypad_4);
}

GLINTFX_TEST(two_untranslated_keys_are_told_apart) {
    // No map translates them: each is unknown, with its own native code (0x200 + virtual key).
    const key_message first = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, 0x41, key_lparam(0, false, false)), &no_map);
    const key_message second = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, 0x42, key_lparam(0, false, false)), &no_map);
    GLINTFX_CHECK(first.key == glintfx::gltfx_physical_key::unknown);
    GLINTFX_CHECK(second.key == glintfx::gltfx_physical_key::unknown);
    GLINTFX_CHECK(first.native_code != second.native_code);
}

GLINTFX_TEST(enter_and_keypad_enter_are_different_keys) {
    const key_message enter = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, VK_RETURN, key_lparam(0x1C, false, false)), &no_map);
    const key_message keypad = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, VK_RETURN, key_lparam(0x1C, true, false)), &no_map);
    GLINTFX_CHECK(enter.key == glintfx::gltfx_physical_key::enter_key);
    GLINTFX_CHECK(keypad.key == glintfx::gltfx_physical_key::keypad_enter);
}

GLINTFX_TEST(left_and_right_shift_are_different_keys) {
    const key_message left = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, VK_SHIFT, key_lparam(0x2A, false, false)), &no_map);
    const key_message right = glintfx::platform::read_key_message(
        keydown(WM_KEYDOWN, VK_SHIFT, key_lparam(0x36, false, false)), &no_map);
    GLINTFX_CHECK(left.key == glintfx::gltfx_physical_key::left_shift);
    GLINTFX_CHECK(right.key == glintfx::gltfx_physical_key::right_shift);
}

#endif // defined(_WIN32)
