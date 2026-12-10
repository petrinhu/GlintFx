// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/evdev_key_usage.hpp"
#include "platform/input/physical_key.hpp"

// evdev_key_usage_test.cpp - atom 2 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1).
// The codes are the Linux values of input-event-codes.h, as listed in tabela-teclas.md.

using glintfx::evdev_key_to_physical;
using glintfx::gltfx_physical_key;

GLINTFX_TEST(letters_and_digits_map_to_their_usage) {
    GLINTFX_CHECK(evdev_key_to_physical(30) == gltfx_physical_key::letter_a); // KEY_A
    GLINTFX_CHECK(evdev_key_to_physical(44) == gltfx_physical_key::letter_z); // KEY_Z
    GLINTFX_CHECK(evdev_key_to_physical(2) == gltfx_physical_key::digit_1);   // KEY_1
    GLINTFX_CHECK(evdev_key_to_physical(11) == gltfx_physical_key::digit_0);  // KEY_0
}

GLINTFX_TEST(unmapped_evdev_code_gives_unknown) {
    GLINTFX_CHECK(evdev_key_to_physical(0) == gltfx_physical_key::unknown);      // KEY_RESERVED
    GLINTFX_CHECK(evdev_key_to_physical(0x2FFF) == gltfx_physical_key::unknown); // not a key
}

GLINTFX_TEST(keypad_divide_and_keypad_comma_match_by_function_not_name) {
    GLINTFX_CHECK(evdev_key_to_physical(98) == gltfx_physical_key::keypad_divide); // KEY_KPSLASH
    GLINTFX_CHECK(evdev_key_to_physical(121) == gltfx_physical_key::keypad_comma); // KEY_KPCOMMA
}
