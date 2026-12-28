// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/scan_code_key_usage.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// scan_code_key_usage_test.cpp - atom 3 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1).
// The Windows scan codes of tabela-teclas.md: the byte, and whether it came with the E0 prefix
// (the extended bit). The round trip (I16) walks the primary code of every key.

using glintfx::gltfx_physical_key;
using glintfx::scan_code_to_physical;

namespace {

struct scan_row {
    gltfx_physical_key key;
    std::uint8_t scan;
    bool extended;
};

// One row per named key: the primary code of tabela-teclas.md. language_5 is listed with
// its own code (0x76), which arrives as f24: the round trip excludes it, for that reason.
constexpr scan_row kScanTable[] = {
    {gltfx_physical_key::letter_a, 0x1E, false},
    {gltfx_physical_key::letter_b, 0x30, false},
    {gltfx_physical_key::letter_c, 0x2E, false},
    {gltfx_physical_key::letter_d, 0x20, false},
    {gltfx_physical_key::letter_e, 0x12, false},
    {gltfx_physical_key::letter_f, 0x21, false},
    {gltfx_physical_key::letter_g, 0x22, false},
    {gltfx_physical_key::letter_h, 0x23, false},
    {gltfx_physical_key::letter_i, 0x17, false},
    {gltfx_physical_key::letter_j, 0x24, false},
    {gltfx_physical_key::letter_k, 0x25, false},
    {gltfx_physical_key::letter_l, 0x26, false},
    {gltfx_physical_key::letter_m, 0x32, false},
    {gltfx_physical_key::letter_n, 0x31, false},
    {gltfx_physical_key::letter_o, 0x18, false},
    {gltfx_physical_key::letter_p, 0x19, false},
    {gltfx_physical_key::letter_q, 0x10, false},
    {gltfx_physical_key::letter_r, 0x13, false},
    {gltfx_physical_key::letter_s, 0x1F, false},
    {gltfx_physical_key::letter_t, 0x14, false},
    {gltfx_physical_key::letter_u, 0x16, false},
    {gltfx_physical_key::letter_v, 0x2F, false},
    {gltfx_physical_key::letter_w, 0x11, false},
    {gltfx_physical_key::letter_x, 0x2D, false},
    {gltfx_physical_key::letter_y, 0x15, false},
    {gltfx_physical_key::letter_z, 0x2C, false},
    {gltfx_physical_key::digit_1, 0x02, false},
    {gltfx_physical_key::digit_2, 0x03, false},
    {gltfx_physical_key::digit_3, 0x04, false},
    {gltfx_physical_key::digit_4, 0x05, false},
    {gltfx_physical_key::digit_5, 0x06, false},
    {gltfx_physical_key::digit_6, 0x07, false},
    {gltfx_physical_key::digit_7, 0x08, false},
    {gltfx_physical_key::digit_8, 0x09, false},
    {gltfx_physical_key::digit_9, 0x0A, false},
    {gltfx_physical_key::digit_0, 0x0B, false},
    {gltfx_physical_key::enter_key, 0x1C, false},
    {gltfx_physical_key::escape_key, 0x01, false},
    {gltfx_physical_key::backspace_key, 0x0E, false},
    {gltfx_physical_key::tab_key, 0x0F, false},
    {gltfx_physical_key::space_key, 0x39, false},
    {gltfx_physical_key::minus_key, 0x0C, false},
    {gltfx_physical_key::equals_key, 0x0D, false},
    {gltfx_physical_key::left_bracket_key, 0x1A, false},
    {gltfx_physical_key::right_bracket_key, 0x1B, false},
    {gltfx_physical_key::backslash_key, 0x2B, false},
    {gltfx_physical_key::semicolon_key, 0x27, false},
    {gltfx_physical_key::apostrophe_key, 0x28, false},
    {gltfx_physical_key::grave_accent_key, 0x29, false},
    {gltfx_physical_key::comma_key, 0x33, false},
    {gltfx_physical_key::period_key, 0x34, false},
    {gltfx_physical_key::slash_key, 0x35, false},
    {gltfx_physical_key::caps_lock_key, 0x3A, false},
    {gltfx_physical_key::f1, 0x3B, false},
    {gltfx_physical_key::f2, 0x3C, false},
    {gltfx_physical_key::f3, 0x3D, false},
    {gltfx_physical_key::f4, 0x3E, false},
    {gltfx_physical_key::f5, 0x3F, false},
    {gltfx_physical_key::f6, 0x40, false},
    {gltfx_physical_key::f7, 0x41, false},
    {gltfx_physical_key::f8, 0x42, false},
    {gltfx_physical_key::f9, 0x43, false},
    {gltfx_physical_key::f10, 0x44, false},
    {gltfx_physical_key::f11, 0x57, false},
    {gltfx_physical_key::f12, 0x58, false},
    {gltfx_physical_key::f13, 0x64, false},
    {gltfx_physical_key::f14, 0x65, false},
    {gltfx_physical_key::f15, 0x66, false},
    {gltfx_physical_key::f16, 0x67, false},
    {gltfx_physical_key::f17, 0x68, false},
    {gltfx_physical_key::f18, 0x69, false},
    {gltfx_physical_key::f19, 0x6A, false},
    {gltfx_physical_key::f20, 0x6B, false},
    {gltfx_physical_key::f21, 0x6C, false},
    {gltfx_physical_key::f22, 0x6D, false},
    {gltfx_physical_key::f23, 0x6E, false},
    {gltfx_physical_key::f24, 0x76, false},
    {gltfx_physical_key::print_screen_key, 0x37, true},
    {gltfx_physical_key::scroll_lock_key, 0x46, false},
    {gltfx_physical_key::pause_key, 0x45, false},
    {gltfx_physical_key::insert_key, 0x52, true},
    {gltfx_physical_key::home_key, 0x47, true},
    {gltfx_physical_key::page_up_key, 0x49, true},
    {gltfx_physical_key::delete_key, 0x53, true},
    {gltfx_physical_key::end_key, 0x4F, true},
    {gltfx_physical_key::page_down_key, 0x51, true},
    {gltfx_physical_key::arrow_right, 0x4D, true},
    {gltfx_physical_key::arrow_left, 0x4B, true},
    {gltfx_physical_key::arrow_down, 0x50, true},
    {gltfx_physical_key::arrow_up, 0x48, true},
    {gltfx_physical_key::num_lock_key, 0x45, true},
    {gltfx_physical_key::keypad_divide, 0x35, true},
    {gltfx_physical_key::keypad_multiply, 0x37, false},
    {gltfx_physical_key::keypad_minus, 0x4A, false},
    {gltfx_physical_key::keypad_plus, 0x4E, false},
    {gltfx_physical_key::keypad_enter, 0x1C, true},
    {gltfx_physical_key::keypad_1, 0x4F, false},
    {gltfx_physical_key::keypad_2, 0x50, false},
    {gltfx_physical_key::keypad_3, 0x51, false},
    {gltfx_physical_key::keypad_4, 0x4B, false},
    {gltfx_physical_key::keypad_5, 0x4C, false},
    {gltfx_physical_key::keypad_6, 0x4D, false},
    {gltfx_physical_key::keypad_7, 0x47, false},
    {gltfx_physical_key::keypad_8, 0x48, false},
    {gltfx_physical_key::keypad_9, 0x49, false},
    {gltfx_physical_key::keypad_0, 0x52, false},
    {gltfx_physical_key::keypad_decimal, 0x53, false},
    {gltfx_physical_key::keypad_equals, 0x59, false},
    {gltfx_physical_key::keypad_comma, 0x7E, false},
    {gltfx_physical_key::non_us_backslash_key, 0x56, false},
    {gltfx_physical_key::context_menu_key, 0x5D, true},
    {gltfx_physical_key::international_1, 0x73, false},
    {gltfx_physical_key::international_2, 0x70, false},
    {gltfx_physical_key::international_3, 0x7D, false},
    {gltfx_physical_key::international_4, 0x79, false},
    {gltfx_physical_key::international_5, 0x7B, false},
    {gltfx_physical_key::international_6, 0x5C, false},
    {gltfx_physical_key::language_1, 0xF2, false},
    {gltfx_physical_key::language_2, 0xF1, false},
    {gltfx_physical_key::language_3, 0x78, false},
    {gltfx_physical_key::language_4, 0x77, false},
    {gltfx_physical_key::language_5, 0x76, false},
    {gltfx_physical_key::left_control, 0x1D, false},
    {gltfx_physical_key::left_shift, 0x2A, false},
    {gltfx_physical_key::left_alt, 0x38, false},
    {gltfx_physical_key::left_super, 0x5B, true},
    {gltfx_physical_key::right_control, 0x1D, true},
    {gltfx_physical_key::right_shift, 0x36, false},
    {gltfx_physical_key::right_alt, 0x38, true},
    {gltfx_physical_key::right_super, 0x5C, true},
};

} // namespace

GLINTFX_TEST(extended_and_plain_scan_code_are_different_keys) {
    GLINTFX_CHECK(scan_code_to_physical(0x1C, false) == gltfx_physical_key::enter_key);
    GLINTFX_CHECK(scan_code_to_physical(0x1C, true) == gltfx_physical_key::keypad_enter);
}

GLINTFX_TEST(num_lock_is_0x45_with_extended_bit_and_pause_is_0x45_without) {
    GLINTFX_CHECK(scan_code_to_physical(0x45, true) == gltfx_physical_key::num_lock_key);
    GLINTFX_CHECK(scan_code_to_physical(0x45, false) == gltfx_physical_key::pause_key);
}

GLINTFX_TEST(ctrl_pause_0xe046_is_pause_and_plain_0x46_is_scroll_lock) {
    GLINTFX_CHECK(scan_code_to_physical(0x46, true) == gltfx_physical_key::pause_key);
    GLINTFX_CHECK(scan_code_to_physical(0x46, false) == gltfx_physical_key::scroll_lock_key);
}

GLINTFX_TEST(print_screen_has_two_codes_both_giving_print_screen) {
    GLINTFX_CHECK(scan_code_to_physical(0x37, true) == gltfx_physical_key::print_screen_key);
    GLINTFX_CHECK(scan_code_to_physical(0x54, false) == gltfx_physical_key::print_screen_key);
}

GLINTFX_TEST(code_0x76_gives_f24_and_never_language_5) {
    GLINTFX_CHECK(scan_code_to_physical(0x76, false) == gltfx_physical_key::f24);
}

GLINTFX_TEST(language_1_and_language_2_accept_both_codes) {
    GLINTFX_CHECK(scan_code_to_physical(0xF2, false) == gltfx_physical_key::language_1);
    GLINTFX_CHECK(scan_code_to_physical(0x72, false) == gltfx_physical_key::language_1);
    GLINTFX_CHECK(scan_code_to_physical(0xF1, false) == gltfx_physical_key::language_2);
    GLINTFX_CHECK(scan_code_to_physical(0x71, false) == gltfx_physical_key::language_2);
}

GLINTFX_TEST(right_shift_is_accepted_with_the_extended_bit) {
    GLINTFX_CHECK(scan_code_to_physical(0x36, false) == gltfx_physical_key::right_shift);
    GLINTFX_CHECK(scan_code_to_physical(0x36, true) == gltfx_physical_key::right_shift);
}

GLINTFX_TEST(international_6_is_0x5c) {
    GLINTFX_CHECK(scan_code_to_physical(0x5C, false) == gltfx_physical_key::international_6);
}

GLINTFX_TEST(every_single_code_key_round_trips_to_the_same_usage) {
    for (const scan_row &row : kScanTable) {
        if (row.key == gltfx_physical_key::language_5) {
            continue; // excluded: no code arrives for it on Windows (0x76 is f24)
        }
        GLINTFX_CHECK(scan_code_to_physical(row.scan, row.extended) == row.key);
    }
}
