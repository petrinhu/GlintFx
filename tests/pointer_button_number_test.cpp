// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/pointer_button_number.hpp"
#include <glintfx/platform/input/input_event.hpp>

// pointer_button_number_test.cpp - atom 4 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1).
// Linux button codes: BTN_LEFT 0x110, BTN_RIGHT 0x111, BTN_MIDDLE 0x112, BTN_SIDE 0x113,
// BTN_EXTRA 0x114. Buttons 6 to 32 keep their number (N2) and have no name in the type.

using glintfx::evdev_button_to_mouse;
using glintfx::gltfx_mouse_button;

namespace {

template <typename Enum> Enum raw_enum(std::uint16_t value) noexcept {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: unnamed numbers
    return static_cast<Enum>(value);
}

} // namespace

GLINTFX_TEST(left_middle_right_are_1_2_3) {
    GLINTFX_CHECK(evdev_button_to_mouse(0x110) == gltfx_mouse_button::left);
    GLINTFX_CHECK(evdev_button_to_mouse(0x112) == gltfx_mouse_button::middle);
    GLINTFX_CHECK(evdev_button_to_mouse(0x111) == gltfx_mouse_button::right);
}

GLINTFX_TEST(side_and_extra_are_4_and_5) {
    GLINTFX_CHECK(evdev_button_to_mouse(0x113) == gltfx_mouse_button::side_1);
    GLINTFX_CHECK(evdev_button_to_mouse(0x114) == gltfx_mouse_button::side_2);
}

GLINTFX_TEST(codes_0x115_to_0x11f_are_6_to_16_and_0x100_to_0x10f_are_17_to_32) {
    for (std::uint16_t code = 0x115; code <= 0x11F; ++code) {
        const auto expected =
            raw_enum<gltfx_mouse_button>(static_cast<std::uint16_t>(6 + (code - 0x115)));
        GLINTFX_CHECK(evdev_button_to_mouse(code) == expected);
    }
    for (std::uint16_t code = 0x100; code <= 0x10F; ++code) {
        const auto expected =
            raw_enum<gltfx_mouse_button>(static_cast<std::uint16_t>(17 + (code - 0x100)));
        GLINTFX_CHECK(evdev_button_to_mouse(code) == expected);
    }
}

GLINTFX_TEST(code_outside_the_mouse_ranges_is_none) {
    GLINTFX_CHECK(evdev_button_to_mouse(0x0) == gltfx_mouse_button::none);
    GLINTFX_CHECK(evdev_button_to_mouse(0x0FF) == gltfx_mouse_button::none);
    GLINTFX_CHECK(evdev_button_to_mouse(0x120) == gltfx_mouse_button::none);
}
