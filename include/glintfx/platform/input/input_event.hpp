// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <type_traits>

#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/input_event.hpp - one thing that happened to the keyboard or to the mouse of a
// window. gltfx_input::events() (input.hpp) lists them, and
// gltfx_loop_callbacks::on_event (platform/loop/loop.hpp) hands them over one at a time.

namespace glintfx {

// 1 to 5 mean the same on every system. side_1 and side_2 are usually "back" and "forward".
// Buttons 6 to 32 have a number and no name here: where the system reports them, they arrive as
// static_cast<gltfx_mouse_button>(6) and so on, and the queries of gltfx_input answer for them.
// Which button gets which of these numbers is up to the system.
// `none` is a button with no number at all: native_code tells one from another. It may get a number
// in a later version.
// Append-only: a value is never renumbered and never reused.
// 16 bits: gltfx_input_event carries this type, and its layout is public;
// a narrower type would change that layout.
// Proved by: pointer_button_number_test (the number of each Linux code).
// Proved by: `side_buttons_are_4_and_5`, `windows_never_produces_a_button_above_5` (Windows).
enum class gltfx_mouse_button : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                // paragraph above
    none = 0,
    left = 1,
    middle = 2,
    right = 3,
    side_1 = 4,
    side_2 = 5,
};

// More kinds will come: ignore a kind you do not know, and give every switch a `default`.
// Append-only: a value is never renumbered and never reused.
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
// state of Caps Lock. Compare the whole value to ask for "only Ctrl". `super` is the key with the
// logo of the system, such as the Windows key.
// AltGr is right_alt, so it counts as `alt` here: on a keyboard that has it, typing "@" can look
// like Alt plus a key. For a shortcut with the left Alt only, test 0x04 in held_modifier_keys.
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
// A release may come with native_code zero, unless the key is `unknown` or the button is `none`:
// match a release with its press by physical_key or by mouse_button.
// events_lost: memory ran out, and the rest of the events of the step are missing from the list. It
// is always the last one there. Its received_at is the one of the first event missing; its
// modifiers and positions are the ones after the last. The queries of gltfx_input counted them all,
// so read the state again from them.
// The size may change before version 1.0: build your program again with each new version.
// Proved by: input_event_layout_test (the place of each field, the number of each kind), and
// input_step_test (the fields of each kind).
// Proved by: input_event_sequence_test (events_lost, with memory denied at the start and later).
struct gltfx_input_event {
    // Grows along one window; never repeats, never goes back. It skips the numbers of lost events.
    std::uint64_t sequence = 0;
    // When this library read it from the system, on the clock of gltfx_now(), and not the moment of
    // the finger: events that waited during a slow frame carry almost the same time.
    gltfx_time_point received_at{};
    gltfx_input_event_kind kind = gltfx_input_event_kind::unknown;
    gltfx_physical_key physical_key = gltfx_physical_key::unknown;
    gltfx_mouse_button mouse_button = gltfx_mouse_button::none;
    // One bit per key, after this event: left_control 0x01, left_shift 0x02, left_alt 0x04,
    // left_super 0x08, then the right ones, 0x10 to 0x80. gltfx_held_modifiers_of() reads it.
    std::uint8_t held_modifier_keys = 0;
    // The user did NOT let go: the window lost the keyboard or the mouse, or the device is gone.
    bool canceled = false;
    // The system's own code; differs between systems. On Windows, a button with a name here has its
    // virtual-key code (VK_LBUTTON and so on).
    // Proved by: `each_button_carries_its_virtual_key_code`.
    std::uint32_t native_code = 0;
    // Where the mouse was at this event, or last was. (0, 0) is the upper left corner of the
    // window's area, y grows DOWN. (0, 0) also before the mouse first enters the window.
    gltfx_vec2_screen mouse_pixel_position{};   // the unit of pixel_size() and of drawing
    gltfx_vec2_screen mouse_logical_position{}; // the unit of logical_size()
    // 1.0 is one notch. A touchpad and a fine wheel send fractions: add them up, and never round
    // each one. +y is AWAY from the user, the opposite sense of the positions; +x is right. A
    // setting of the system ("natural scrolling") can turn both around.
    gltfx_vec2_screen wheel_notches{};
};

static_assert(std::is_standard_layout_v<gltfx_input_event>);
static_assert(std::is_trivially_copyable_v<gltfx_input_event>);
static_assert(sizeof(gltfx_input_event) == 56);

// What was held at this event. For a shortcut, ask this, and not gltfx_input::held_modifiers():
// Ctrl can be up again at the end of the step.
// Proved by: input_event_layout_test (each of the eight bits, one at a time).
[[nodiscard]] constexpr gltfx_held_modifiers
gltfx_held_modifiers_of(const gltfx_input_event &event) noexcept {
    const unsigned keys = event.held_modifier_keys;
    return gltfx_held_modifiers{.shift = (keys & 0x22U) != 0U,
                                .control = (keys & 0x11U) != 0U,
                                .alt = (keys & 0x44U) != 0U,
                                .super = (keys & 0x88U) != 0U};
}

} // namespace glintfx
