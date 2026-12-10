// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// platform/input/input_event.hpp - atom 4 of INPUT-SEQUENCE-CORE: the event type of
// plano-entrada.md section 10.2, born internal (N1) and without the export header (E2).

#include <cstdint>
#include <type_traits>

#include "platform/input/physical_key.hpp"
#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>

namespace glintfx {

// 1 to 5 mean the same on every system. side_1 and side_2 are usually "back" and "forward". Higher
// numbers arrive as their own value of this type, where the system reports them.
// 16 bits: gltfx_input_event carries this type, and its layout is public;
// a narrower type would change that layout.
enum class gltfx_mouse_button : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                // paragraph above
    none = 0,
    left = 1,
    middle = 2,
    right = 3,
    side_1 = 4,
    side_2 = 5,
};

// A list that only grows: ignore a kind you do not know.
// 16 bits: gltfx_input_event carries this type, and its layout is public;
// a narrower type would change that layout.
enum class gltfx_input_event_kind : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                    // paragraph above
    unknown = 0,
    key_pressed = 1,
    key_released = 2,
    key_repeated = 3,
    focus_gained = 4,
    focus_lost = 5,
    mouse_entered = 6,
    mouse_exited = 7,
    mouse_moved = 8,
    mouse_button_pressed = 9,
    mouse_button_released = 10,
    wheel_scrolled = 11,
    events_lost = 12,
};

// Modifiers by the PLACE of the key, left and right together, never by the layout, and never the
// state of Caps Lock. Compare the whole value to ask for "only Ctrl".
struct gltfx_held_modifiers {
    bool shift = false;
    bool control = false;
    bool alt = false;
    bool super = false;

    friend constexpr bool operator==(const gltfx_held_modifiers &,
                                     const gltfx_held_modifiers &) noexcept = default;
};

// Every event carries sequence, received_at, kind, held_modifier_keys and the two mouse positions.
// Beyond those:
//   key_pressed, key_repeated                       physical_key, native_code
//   key_released                                    physical_key, native_code, canceled
//   mouse_button_pressed                            mouse_button, native_code
//   mouse_button_released                           mouse_button, native_code, canceled
//   wheel_scrolled                                  wheel_notches
// A field its kind does not list is zero.
// A release with canceled = true has native_code only when the key is `unknown` or the button is
// `none`; with a named key or a numbered button it is zero.
// The size may change before version 1.0.
struct gltfx_input_event {
    std::uint64_t sequence = 0;     // grows along one window; never repeats, never goes back
    gltfx_time_point received_at{}; // when this library received it
    gltfx_input_event_kind kind = gltfx_input_event_kind::unknown;
    gltfx_physical_key physical_key = gltfx_physical_key::unknown;
    gltfx_mouse_button mouse_button = gltfx_mouse_button::none;
    // One bit per key, after this event: left_control 0x01, left_shift 0x02, left_alt 0x04,
    // left_super 0x08, then the right ones, 0x10 to 0x80. gltfx_held_modifiers_of() reads it.
    std::uint8_t held_modifier_keys = 0;
    // The user did NOT let go: the window lost the keyboard or the mouse, or the device is gone.
    bool canceled = false;
    std::uint32_t native_code = 0; // the system's own code; differs between systems
    // Where the mouse was at this event, or last was. (0, 0) is the upper left corner of the
    // window's area, y grows DOWN.
    gltfx_vec2_screen mouse_pixel_position{};   // the unit of pixel_size() and of drawing
    gltfx_vec2_screen mouse_logical_position{}; // the unit of logical_size()
    // 1.0 is one notch. +y is AWAY from the user, the opposite sense of the positions; +x is right.
    gltfx_vec2_screen wheel_notches{};
};

static_assert(std::is_standard_layout_v<gltfx_input_event>);
static_assert(std::is_trivially_copyable_v<gltfx_input_event>);
static_assert(sizeof(gltfx_input_event) == 56);

[[nodiscard]] constexpr gltfx_held_modifiers
gltfx_held_modifiers_of(const gltfx_input_event &event) noexcept {
    const unsigned keys = event.held_modifier_keys;
    return gltfx_held_modifiers{.shift = (keys & 0x22U) != 0U,
                                .control = (keys & 0x11U) != 0U,
                                .alt = (keys & 0x44U) != 0U,
                                .super = (keys & 0x88U) != 0U};
}

} // namespace glintfx
