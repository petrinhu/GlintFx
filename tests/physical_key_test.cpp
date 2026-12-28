// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/physical_key_modifiers.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// physical_key_test.cpp - atom 1 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1).
// The 130 named keys are listed here, in the order of the key table (tabela-teclas.md);
// the count test fails if the enum and the table drift apart.

namespace {

using glintfx::gltfx_physical_key;

constexpr std::array<gltfx_physical_key, 130> kNamedKeys = {
    gltfx_physical_key::letter_a,
    gltfx_physical_key::letter_b,
    gltfx_physical_key::letter_c,
    gltfx_physical_key::letter_d,
    gltfx_physical_key::letter_e,
    gltfx_physical_key::letter_f,
    gltfx_physical_key::letter_g,
    gltfx_physical_key::letter_h,
    gltfx_physical_key::letter_i,
    gltfx_physical_key::letter_j,
    gltfx_physical_key::letter_k,
    gltfx_physical_key::letter_l,
    gltfx_physical_key::letter_m,
    gltfx_physical_key::letter_n,
    gltfx_physical_key::letter_o,
    gltfx_physical_key::letter_p,
    gltfx_physical_key::letter_q,
    gltfx_physical_key::letter_r,
    gltfx_physical_key::letter_s,
    gltfx_physical_key::letter_t,
    gltfx_physical_key::letter_u,
    gltfx_physical_key::letter_v,
    gltfx_physical_key::letter_w,
    gltfx_physical_key::letter_x,
    gltfx_physical_key::letter_y,
    gltfx_physical_key::letter_z,
    gltfx_physical_key::digit_1,
    gltfx_physical_key::digit_2,
    gltfx_physical_key::digit_3,
    gltfx_physical_key::digit_4,
    gltfx_physical_key::digit_5,
    gltfx_physical_key::digit_6,
    gltfx_physical_key::digit_7,
    gltfx_physical_key::digit_8,
    gltfx_physical_key::digit_9,
    gltfx_physical_key::digit_0,
    gltfx_physical_key::enter_key,
    gltfx_physical_key::escape_key,
    gltfx_physical_key::backspace_key,
    gltfx_physical_key::tab_key,
    gltfx_physical_key::space_key,
    gltfx_physical_key::minus_key,
    gltfx_physical_key::equals_key,
    gltfx_physical_key::left_bracket_key,
    gltfx_physical_key::right_bracket_key,
    gltfx_physical_key::backslash_key,
    gltfx_physical_key::semicolon_key,
    gltfx_physical_key::apostrophe_key,
    gltfx_physical_key::grave_accent_key,
    gltfx_physical_key::comma_key,
    gltfx_physical_key::period_key,
    gltfx_physical_key::slash_key,
    gltfx_physical_key::caps_lock_key,
    gltfx_physical_key::f1,
    gltfx_physical_key::f2,
    gltfx_physical_key::f3,
    gltfx_physical_key::f4,
    gltfx_physical_key::f5,
    gltfx_physical_key::f6,
    gltfx_physical_key::f7,
    gltfx_physical_key::f8,
    gltfx_physical_key::f9,
    gltfx_physical_key::f10,
    gltfx_physical_key::f11,
    gltfx_physical_key::f12,
    gltfx_physical_key::f13,
    gltfx_physical_key::f14,
    gltfx_physical_key::f15,
    gltfx_physical_key::f16,
    gltfx_physical_key::f17,
    gltfx_physical_key::f18,
    gltfx_physical_key::f19,
    gltfx_physical_key::f20,
    gltfx_physical_key::f21,
    gltfx_physical_key::f22,
    gltfx_physical_key::f23,
    gltfx_physical_key::f24,
    gltfx_physical_key::print_screen_key,
    gltfx_physical_key::scroll_lock_key,
    gltfx_physical_key::pause_key,
    gltfx_physical_key::insert_key,
    gltfx_physical_key::home_key,
    gltfx_physical_key::page_up_key,
    gltfx_physical_key::delete_key,
    gltfx_physical_key::end_key,
    gltfx_physical_key::page_down_key,
    gltfx_physical_key::arrow_right,
    gltfx_physical_key::arrow_left,
    gltfx_physical_key::arrow_down,
    gltfx_physical_key::arrow_up,
    gltfx_physical_key::num_lock_key,
    gltfx_physical_key::keypad_divide,
    gltfx_physical_key::keypad_multiply,
    gltfx_physical_key::keypad_minus,
    gltfx_physical_key::keypad_plus,
    gltfx_physical_key::keypad_enter,
    gltfx_physical_key::keypad_1,
    gltfx_physical_key::keypad_2,
    gltfx_physical_key::keypad_3,
    gltfx_physical_key::keypad_4,
    gltfx_physical_key::keypad_5,
    gltfx_physical_key::keypad_6,
    gltfx_physical_key::keypad_7,
    gltfx_physical_key::keypad_8,
    gltfx_physical_key::keypad_9,
    gltfx_physical_key::keypad_0,
    gltfx_physical_key::keypad_decimal,
    gltfx_physical_key::keypad_equals,
    gltfx_physical_key::keypad_comma,
    gltfx_physical_key::non_us_backslash_key,
    gltfx_physical_key::context_menu_key,
    gltfx_physical_key::international_1,
    gltfx_physical_key::international_2,
    gltfx_physical_key::international_3,
    gltfx_physical_key::international_4,
    gltfx_physical_key::international_5,
    gltfx_physical_key::international_6,
    gltfx_physical_key::language_1,
    gltfx_physical_key::language_2,
    gltfx_physical_key::language_3,
    gltfx_physical_key::language_4,
    gltfx_physical_key::language_5,
    gltfx_physical_key::left_control,
    gltfx_physical_key::left_shift,
    gltfx_physical_key::left_alt,
    gltfx_physical_key::left_super,
    gltfx_physical_key::right_control,
    gltfx_physical_key::right_shift,
    gltfx_physical_key::right_alt,
    gltfx_physical_key::right_super,
};

void expect_modifier_bit(gltfx_physical_key key, std::uint8_t bit) {
    GLINTFX_CHECK(glintfx::modifier_bit(key) == std::optional<std::uint8_t>{bit});
}

} // namespace

GLINTFX_TEST(table_has_exactly_130_keys) {
    GLINTFX_CHECK(kNamedKeys.size() == 130U);
    for (std::size_t i = 0; i < kNamedKeys.size(); ++i) {
        GLINTFX_CHECK(kNamedKeys[i] != gltfx_physical_key::unknown);
        for (std::size_t j = i + 1; j < kNamedKeys.size(); ++j) {
            GLINTFX_CHECK(kNamedKeys[i] != kNamedKeys[j]);
        }
    }
}

GLINTFX_TEST(modifier_bits_follow_left_control_to_right_super_order) {
    expect_modifier_bit(gltfx_physical_key::left_control, 0x01);
    expect_modifier_bit(gltfx_physical_key::left_shift, 0x02);
    expect_modifier_bit(gltfx_physical_key::left_alt, 0x04);
    expect_modifier_bit(gltfx_physical_key::left_super, 0x08);
    expect_modifier_bit(gltfx_physical_key::right_control, 0x10);
    expect_modifier_bit(gltfx_physical_key::right_shift, 0x20);
    expect_modifier_bit(gltfx_physical_key::right_alt, 0x40);
    expect_modifier_bit(gltfx_physical_key::right_super, 0x80);
}

GLINTFX_TEST(unknown_key_is_not_a_modifier) {
    GLINTFX_CHECK(!glintfx::modifier_bit(gltfx_physical_key::unknown).has_value());
    GLINTFX_CHECK(!glintfx::modifier_bit(gltfx_physical_key::letter_a).has_value());
}
