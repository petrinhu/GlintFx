// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/held_inputs.hpp"

// held_inputs_test.cpp - atom 6 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1), with the
// three I11 cases that depend on this state: unknown keys and buttons are told apart by native
// code, and an unknown key past 1024 is not tracked.

using glintfx::button_slot;
using glintfx::gltfx_mouse_button;
using glintfx::gltfx_physical_key;
using glintfx::held_inputs;
using glintfx::key_slot;

namespace {

template <typename Enum> Enum raw_enum(std::uint16_t value) noexcept {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: unnamed numbers
    return static_cast<Enum>(value);
}

} // namespace

GLINTFX_TEST(second_press_without_release_is_not_a_change) {
    held_inputs held;
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(!held.press(key_slot{gltfx_physical_key::letter_a, 0}));
}

GLINTFX_TEST(release_without_a_press_is_not_a_change) {
    held_inputs held;
    GLINTFX_CHECK(!held.release(key_slot{gltfx_physical_key::letter_a, 0}));
}

GLINTFX_TEST(modifier_bits_reflect_held_modifiers_only) {
    held_inputs held;
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::left_shift, 0}));
    GLINTFX_CHECK(held.modifier_bits() == 0x02);
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(held.modifier_bits() == 0x02);
    GLINTFX_CHECK(held.release(key_slot{gltfx_physical_key::left_shift, 0}));
    GLINTFX_CHECK(held.modifier_bits() == 0x00);
}

GLINTFX_TEST(button_7_is_down_until_released) {
    held_inputs held;
    const button_slot seventh{raw_enum<gltfx_mouse_button>(7), 0x116};
    GLINTFX_CHECK(held.press(seventh));
    GLINTFX_CHECK(!held.press(seventh));
    GLINTFX_CHECK(held.release(seventh));
}

GLINTFX_TEST(two_unknown_keys_are_told_apart_by_native_code) {
    held_inputs held;
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::unknown, 0x10}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::unknown, 0x11}));
    GLINTFX_CHECK(held.release(key_slot{gltfx_physical_key::unknown, 0x10}));
    GLINTFX_CHECK(held.release(key_slot{gltfx_physical_key::unknown, 0x11}));
}

GLINTFX_TEST(two_unknown_buttons_are_told_apart_by_native_code) {
    held_inputs held;
    GLINTFX_CHECK(held.press(button_slot{gltfx_mouse_button::none, 0x200}));
    GLINTFX_CHECK(held.press(button_slot{gltfx_mouse_button::none, 0x201}));
}

GLINTFX_TEST(unknown_key_beyond_1024_is_listed_but_not_tracked) {
    held_inputs held;
    GLINTFX_CHECK(!held.press(key_slot{gltfx_physical_key::unknown, 1024}));
    GLINTFX_CHECK(!held.release(key_slot{gltfx_physical_key::unknown, 1024}));
}

GLINTFX_TEST(is_down_reports_what_is_held) {
    held_inputs held;
    GLINTFX_CHECK(!held.is_down(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(held.is_down(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::unknown, 0x10}));
    GLINTFX_CHECK(held.is_down(key_slot{gltfx_physical_key::unknown, 0x10}));
    const button_slot seventh{raw_enum<gltfx_mouse_button>(7), 0x116};
    GLINTFX_CHECK(held.press(seventh));
    GLINTFX_CHECK(held.is_down(seventh));
}

GLINTFX_TEST(out_of_range_known_key_is_never_down_and_changes_nothing) {
    held_inputs held;
    const key_slot beyond{raw_enum<gltfx_physical_key>(256), 0};
    GLINTFX_CHECK(!held.press(beyond));
    GLINTFX_CHECK(!held.is_down(beyond));
    GLINTFX_CHECK(held.modifier_bits() == 0);
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(held.is_down(key_slot{gltfx_physical_key::letter_a, 0}));
}

GLINTFX_TEST(out_of_range_button_is_never_down_and_changes_nothing) {
    held_inputs held;
    const button_slot beyond{raw_enum<gltfx_mouse_button>(65), 0x200};
    GLINTFX_CHECK(!held.press(beyond));
    GLINTFX_CHECK(!held.is_down(beyond));
    GLINTFX_CHECK(held.press(button_slot{gltfx_mouse_button::left, 0x110}));
    GLINTFX_CHECK(!held.is_down(beyond));
    GLINTFX_CHECK(held.is_down(button_slot{gltfx_mouse_button::left, 0x110}));
}
