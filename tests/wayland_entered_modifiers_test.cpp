// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <span>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/entered_modifiers.hpp"

// wayland_entered_modifiers_test.cpp - WL-KEYBOARD atom 3 (ordem-wl-
// entrada.md section 2.1): the modifiers already held when the surface
// is entered come from the wl_keyboard.enter key list, one bit each, in
// the held_modifier_keys layout. Codes are Linux input-event-codes.h values.

GLINTFX_TEST(empty_key_list_has_no_modifiers) {
    const std::span<const std::uint32_t> none;

    GLINTFX_CHECK(glintfx::platform::entered_modifier_bits(none) == 0);
}

GLINTFX_TEST(left_shift_code_sets_its_bit) {
    const std::array<std::uint32_t, 1> keys{42}; // KEY_LEFTSHIFT

    GLINTFX_CHECK(glintfx::platform::entered_modifier_bits(keys) == 0x02);
}

GLINTFX_TEST(right_control_code_sets_its_bit) {
    const std::array<std::uint32_t, 1> keys{97}; // KEY_RIGHTCTRL

    GLINTFX_CHECK(glintfx::platform::entered_modifier_bits(keys) == 0x10);
}

GLINTFX_TEST(two_modifiers_in_the_list_add_their_bits) {
    const std::array<std::uint32_t, 2> keys{29, 125}; // KEY_LEFTCTRL, KEY_LEFTMETA

    GLINTFX_CHECK(glintfx::platform::entered_modifier_bits(keys) == 0x09);
}

GLINTFX_TEST(ordinary_keys_in_the_list_give_no_modifier) {
    const std::array<std::uint32_t, 2> keys{30, 57}; // KEY_A, KEY_SPACE

    GLINTFX_CHECK(glintfx::platform::entered_modifier_bits(keys) == 0);
}

GLINTFX_TEST(unknown_code_gives_no_modifier) {
    const std::array<std::uint32_t, 1> keys{65535};

    GLINTFX_CHECK(glintfx::platform::entered_modifier_bits(keys) == 0);
}
