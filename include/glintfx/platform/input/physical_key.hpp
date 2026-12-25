// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <string_view>

#include <glintfx/export.hpp>

// platform/input/physical_key.hpp - which key of the keyboard was pressed, by its place.

namespace glintfx {

// The PLACE of a key on the keyboard, never the letter printed on it.
// letter_z is the key that has Z on a United States keyboard. On a French one that place prints W:
// Ctrl+letter_z there is the user pressing Ctrl+W. Use this type for movement and for actions the
// player can rebind. It does not say what was typed (a name, a chat line), nor which key prints a
// given letter (the shortcuts undo and copy): both need the layout, which this library does not
// read yet.
// The value is the HID usage of the key (page 0x07), the same on every system: save this value, and
// never native_code. Append-only: a value is never renumbered and never reused.
// A key this library has no name for arrives as `unknown`, with native_code. It may get a name in a
// later version, so a screen that rebinds keys must refuse `unknown`.
// 16 bits: gltfx_input_event carries this type, and its layout is public;
// a narrower type would change that layout.
// Proved by: evdev_key_usage_test (the key of each Linux code) and scan_code_key_usage_test (the
// key of each Windows code).
enum class gltfx_physical_key : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                // paragraph above
    unknown = 0,
    letter_a = 0x04,
    letter_b = 0x05,
    letter_c = 0x06,
    letter_d = 0x07,
    letter_e = 0x08,
    letter_f = 0x09,
    letter_g = 0x0A,
    letter_h = 0x0B,
    letter_i = 0x0C,
    letter_j = 0x0D,
    letter_k = 0x0E,
    letter_l = 0x0F,
    letter_m = 0x10,
    letter_n = 0x11,
    letter_o = 0x12,
    letter_p = 0x13,
    letter_q = 0x14,
    letter_r = 0x15,
    letter_s = 0x16,
    letter_t = 0x17,
    letter_u = 0x18,
    letter_v = 0x19,
    letter_w = 0x1A,
    letter_x = 0x1B,
    letter_y = 0x1C,
    letter_z = 0x1D,
    digit_1 = 0x1E,
    digit_2 = 0x1F,
    digit_3 = 0x20,
    digit_4 = 0x21,
    digit_5 = 0x22,
    digit_6 = 0x23,
    digit_7 = 0x24,
    digit_8 = 0x25,
    digit_9 = 0x26,
    digit_0 = 0x27,
    enter_key = 0x28,
    escape_key = 0x29,
    backspace_key = 0x2A,
    tab_key = 0x2B,
    space_key = 0x2C,
    minus_key = 0x2D,
    equals_key = 0x2E,
    left_bracket_key = 0x2F,
    right_bracket_key = 0x30,
    backslash_key = 0x31, // also the # key of many European keyboards
    semicolon_key = 0x33,
    apostrophe_key = 0x34,
    grave_accent_key = 0x35,
    comma_key = 0x36,
    period_key = 0x37,
    slash_key = 0x38,
    caps_lock_key = 0x39,
    f1 = 0x3A,
    f2 = 0x3B,
    f3 = 0x3C,
    f4 = 0x3D,
    f5 = 0x3E,
    f6 = 0x3F,
    f7 = 0x40,
    f8 = 0x41,
    f9 = 0x42,
    f10 = 0x43,
    f11 = 0x44,
    f12 = 0x45,
    f13 = 0x68,
    f14 = 0x69,
    f15 = 0x6A,
    f16 = 0x6B,
    f17 = 0x6C,
    f18 = 0x6D,
    f19 = 0x6E,
    f20 = 0x6F,
    f21 = 0x70,
    f22 = 0x71,
    f23 = 0x72,
    f24 = 0x73,
    print_screen_key = 0x46, // Windows reports only its release: press and release arrive together
    scroll_lock_key = 0x47,
    pause_key = 0x48,
    insert_key = 0x49,
    home_key = 0x4A,
    page_up_key = 0x4B,
    delete_key = 0x4C, // the forward one; backspace_key is the other
    end_key = 0x4D,
    page_down_key = 0x4E,
    arrow_right = 0x4F,
    arrow_left = 0x50,
    arrow_down = 0x51,
    arrow_up = 0x52,
    num_lock_key = 0x53,
    keypad_divide = 0x54,
    keypad_multiply = 0x55,
    keypad_minus = 0x56,
    keypad_plus = 0x57,
    keypad_enter = 0x58,
    keypad_1 = 0x59,
    keypad_2 = 0x5A,
    keypad_3 = 0x5B,
    keypad_4 = 0x5C,
    keypad_5 = 0x5D,
    keypad_6 = 0x5E,
    keypad_7 = 0x5F,
    keypad_8 = 0x60,
    keypad_9 = 0x61,
    keypad_0 = 0x62,
    keypad_decimal = 0x63,
    keypad_equals = 0x67,
    keypad_comma = 0x85,
    non_us_backslash_key = 0x64, // between left_shift and the Z position, on keyboards that have it
    context_menu_key = 0x65,     // opens the context menu
    international_1 = 0x87,      // "/ ?" on Brazilian keyboards, backslash on Japanese ones
    international_2 = 0x88,
    international_3 = 0x89,
    international_4 = 0x8A,
    international_5 = 0x8B,
    international_6 = 0x8C,
    language_1 = 0x90, // Windows reports only its release: press and release arrive together
    language_2 = 0x91, // same as language_1
    language_3 = 0x92,
    language_4 = 0x93,
    language_5 = 0x94, // never arrives on Windows, where it shares a code with f24
    left_control = 0xE0,
    left_shift = 0xE1,
    left_alt = 0xE2,
    left_super = 0xE3,
    right_control = 0xE4,
    right_shift = 0xE5,
    right_alt = 0xE6,
    right_super = 0xE7,
};

// The enumerator's own name ("letter_a", "enter_key"), in English, for logs. It is NOT what is
// printed on the key. "unknown" for a value outside the list. No function reads the name back: in a
// settings file, save the number.
// Proved by: `every_key_has_its_own_enumerator_as_name`, `a_value_outside_the_list_is_unknown`.
[[nodiscard]] GLINTFX_API std::string_view gltfx_physical_key_name(gltfx_physical_key key) noexcept;

} // namespace glintfx
