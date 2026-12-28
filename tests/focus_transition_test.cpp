// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/focus_transition.hpp"
#include "platform/input/held_inputs.hpp"

// focus_transition_test.cpp - atom 7 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1), with
// the I5 and I6 cases. The fixed order of cancelled releases is the one of the header.

using glintfx::button_slot;
using glintfx::cancel_buttons;
using glintfx::cancel_keys;
using glintfx::gain_focus;
using glintfx::gltfx_mouse_button;
using glintfx::gltfx_physical_key;
using glintfx::held_inputs;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::key_slot;

namespace {

constexpr glintfx::gltfx_time_point kWhen{100};

gltfx_mouse_button numbered(std::uint16_t number) {
    return static_cast<gltfx_mouse_button>(number);
}

} // namespace

GLINTFX_TEST(three_keys_and_one_button_down_give_four_canceled_releases_before_focus_lost) {
    held_inputs held;
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_b, 0}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::left_shift, 0}));
    GLINTFX_CHECK(held.press(button_slot{gltfx_mouse_button::left, 0x110}));
    std::array<input_fact, 8> out{};
    const std::size_t keys = cancel_keys(held, kWhen, out);
    const std::size_t buttons =
        cancel_buttons(held, kWhen, std::span<input_fact>(out).subspan(keys));
    GLINTFX_CHECK(keys == 3);
    GLINTFX_CHECK(buttons == 1);
    for (std::size_t i = 0; i < keys + buttons; ++i) {
        GLINTFX_CHECK(out[i].canceled);
    }
}

GLINTFX_TEST(synthesized_releases_come_out_in_a_fixed_order) {
    held_inputs held;
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_c, 0}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_a, 0}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::left_shift, 0}));
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::unknown, 0x20}));
    GLINTFX_CHECK(held.press(button_slot{gltfx_mouse_button::none, 0x300}));
    GLINTFX_CHECK(held.press(button_slot{numbered(3), 0x111}));
    GLINTFX_CHECK(held.press(button_slot{gltfx_mouse_button::none, 0x200}));
    std::array<input_fact, 16> out{};
    const std::size_t keys = cancel_keys(held, kWhen, out);
    const std::size_t buttons =
        cancel_buttons(held, kWhen, std::span<input_fact>(out).subspan(keys));
    GLINTFX_CHECK(keys == 4);
    GLINTFX_CHECK(buttons == 3);
    GLINTFX_CHECK(out[0].key == gltfx_physical_key::letter_a);
    GLINTFX_CHECK(out[1].key == gltfx_physical_key::letter_c);
    GLINTFX_CHECK(out[2].key == gltfx_physical_key::left_shift);
    GLINTFX_CHECK(out[3].key == gltfx_physical_key::unknown && out[3].native_code == 0x20);
    GLINTFX_CHECK(out[4].button == numbered(3));
    GLINTFX_CHECK(out[5].button == gltfx_mouse_button::none && out[5].native_code == 0x200);
    GLINTFX_CHECK(out[6].button == gltfx_mouse_button::none && out[6].native_code == 0x300);
}

GLINTFX_TEST(a_release_after_focus_lost_is_ignored) {
    held_inputs held;
    GLINTFX_CHECK(held.press(key_slot{gltfx_physical_key::letter_a, 0}));
    std::array<input_fact, 4> out{};
    GLINTFX_CHECK(cancel_keys(held, kWhen, out) == 1);
    GLINTFX_CHECK(!held.release(key_slot{gltfx_physical_key::letter_a, 0}));
}

GLINTFX_TEST(losing_the_pointer_with_a_button_down_cancels_it) {
    held_inputs held;
    GLINTFX_CHECK(held.press(button_slot{numbered(1), 0x110}));
    std::array<input_fact, 2> out{};
    GLINTFX_CHECK(cancel_buttons(held, kWhen, out) == 1);
    GLINTFX_CHECK(out[0].kind == input_fact_kind::mouse_button_released);
    GLINTFX_CHECK(out[0].canceled);
}

GLINTFX_TEST(shift_held_at_gain_is_down_and_its_release_counts_as_release_only) {
    held_inputs held;
    gain_focus(held, 0x02);
    GLINTFX_CHECK(held.modifier_bits() == 0x02);
    GLINTFX_CHECK(held.release(key_slot{gltfx_physical_key::left_shift, 0}));
}

GLINTFX_TEST(ctrl_alt_super_held_at_gain_behave_like_shift) {
    held_inputs held;
    gain_focus(held, 0x01U | 0x04U | 0x08U);
    GLINTFX_CHECK(held.modifier_bits() == 0x0D);
    GLINTFX_CHECK(held.release(key_slot{gltfx_physical_key::left_control, 0}));
    GLINTFX_CHECK(held.release(key_slot{gltfx_physical_key::left_alt, 0}));
    GLINTFX_CHECK(held.release(key_slot{gltfx_physical_key::left_super, 0}));
}

GLINTFX_TEST(letter_held_at_gain_is_not_down_and_its_release_is_ignored) {
    held_inputs held;
    gain_focus(held, 0x00);
    GLINTFX_CHECK(!held.release(key_slot{gltfx_physical_key::letter_a, 0}));
}
