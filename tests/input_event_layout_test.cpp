// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <cstdint>

#include <glintfx/platform/input/input_event.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// The public binary form of an input event, pinned field by field. A field moved or resized
// is a break for every consumer that reads the array, so each offset is written here.
// The bytes after native_code and the four bytes of trailing padding are not a promise; a field
// of up to four bytes fits there without changing the size.

using glintfx::gltfx_held_modifiers;
using glintfx::gltfx_input_event;
using glintfx::gltfx_input_event_kind;

static_assert(sizeof(gltfx_input_event) == 56);
static_assert(sizeof(gltfx_held_modifiers) == 4);

GLINTFX_TEST(input_event_has_the_public_size) { GLINTFX_CHECK(sizeof(gltfx_input_event) == 56); }

GLINTFX_TEST(every_field_sits_at_its_offset) {
    GLINTFX_CHECK(offsetof(gltfx_input_event, sequence) == 0);
    GLINTFX_CHECK(offsetof(gltfx_input_event, received_at) == 8);
    GLINTFX_CHECK(offsetof(gltfx_input_event, kind) == 16);
    GLINTFX_CHECK(offsetof(gltfx_input_event, physical_key) == 18);
    GLINTFX_CHECK(offsetof(gltfx_input_event, mouse_button) == 20);
    GLINTFX_CHECK(offsetof(gltfx_input_event, held_modifier_keys) == 22);
    GLINTFX_CHECK(offsetof(gltfx_input_event, canceled) == 23);
    GLINTFX_CHECK(offsetof(gltfx_input_event, native_code) == 24);
    GLINTFX_CHECK(offsetof(gltfx_input_event, mouse_pixel_position) == 28);
    GLINTFX_CHECK(offsetof(gltfx_input_event, mouse_logical_position) == 36);
    GLINTFX_CHECK(offsetof(gltfx_input_event, wheel_notches) == 44);
}

GLINTFX_TEST(every_kind_keeps_its_number) {
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::unknown) == 0);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::key_pressed) == 1);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::key_released) == 2);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::key_repeated) == 3);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::focus_gained) == 4);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::focus_lost) == 5);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::mouse_entered) == 6);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::mouse_exited) == 7);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::mouse_moved) == 8);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::mouse_button_pressed) == 9);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::mouse_button_released) == 10);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::wheel_scrolled) == 11);
    GLINTFX_CHECK(static_cast<std::uint16_t>(gltfx_input_event_kind::events_lost) == 12);
}

// OPC-4: the held modifiers are four bools, in this order, one byte each.
GLINTFX_TEST(held_modifiers_are_four_bools) {
    GLINTFX_CHECK(sizeof(gltfx_held_modifiers) == 4);
    GLINTFX_CHECK(offsetof(gltfx_held_modifiers, shift) == 0);
    GLINTFX_CHECK(offsetof(gltfx_held_modifiers, control) == 1);
    GLINTFX_CHECK(offsetof(gltfx_held_modifiers, alt) == 2);
    GLINTFX_CHECK(offsetof(gltfx_held_modifiers, super) == 3);
}
