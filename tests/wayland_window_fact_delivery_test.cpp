// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <glintfx/core/time.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/evdev_key_usage.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/input/input_step_roster.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/window_fact_delivery.hpp"
#include "platform/wayland/window_input.hpp"
#include "platform/window/window_state.hpp"

// wayland_window_fact_delivery_test.cpp - INPUT-EVENTS atom 6 (ordem section 3.1, rules 6 of
// section 3.2, and the test table of section 6). The facts are built by hand and the clock is
// the one close_step receives, as in wayland_window_input_test.cpp.

namespace {

using glintfx::gltfx_duration;
using glintfx::gltfx_time_point;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::input_step_member;
using glintfx::input_step_roster;
using glintfx::platform::wayland_window_input;
using glintfx::platform::window_fact_delivery;
using glintfx::platform::window_state;

constexpr std::uint32_t k_evdev_a = 30;
constexpr std::uint32_t k_rate = 25;
constexpr std::int64_t k_millisecond = 1000000;
constexpr std::int64_t k_delay_ms = 600;

input_fact key_pressed(std::uint32_t code) {
    input_fact fact{};
    fact.kind = input_fact_kind::key_pressed;
    fact.native_code = code;
    fact.key = glintfx::evdev_key_to_physical(static_cast<std::uint16_t>(code));
    fact.received_at = gltfx_time_point{0};
    return fact;
}

} // namespace

// The rate arrives while no window is open; a window opened afterwards must still repeat at it.
// Without give_current_rate() the window has no rate, and the repeat at 700 ms never comes.
GLINTFX_TEST(a_window_opened_after_the_rate_arrived_repeats_at_that_rate) {
    input_step_roster roster;
    window_fact_delivery delivery(roster);
    const glintfx::platform::input_fact_sink sink = delivery.sink();
    sink.repeat_changed(sink.context, k_rate, gltfx_duration{k_delay_ms * k_millisecond});

    window_state state;
    wayland_window_input window(state);
    input_step_member member{};
    member.context = &window;
    roster.join(member);
    delivery.give_current_rate(window);

    sink.deliver(sink.context, member.id, key_pressed(k_evdev_a));
    window.close_step(gltfx_time_point{0});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 0);
    window.close_step(gltfx_time_point{700 * k_millisecond});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 1);
    roster.leave(member);
}

// A fact for an id that no window holds is dropped: the window closed between the seat's event
// and the delivery. The window that is still open does not see it.
GLINTFX_TEST(a_fact_for_an_unknown_window_is_ignored) {
    input_step_roster roster;
    window_fact_delivery delivery(roster);
    const glintfx::platform::input_fact_sink sink = delivery.sink();

    window_state state;
    wayland_window_input window(state);
    input_step_member member{};
    member.context = &window;
    roster.join(member);

    const std::uint32_t unknown_id = member.id + 1000;
    sink.deliver(sink.context, unknown_id, key_pressed(k_evdev_a));
    window.close_step(gltfx_time_point{0});
    // Nothing reached the window: no event, no press, and the key is not down.
    GLINTFX_CHECK(window.step().events().empty());
    GLINTFX_CHECK(window.step().key_presses(glintfx::evdev_key_to_physical(k_evdev_a)) == 0);
    GLINTFX_CHECK(!window.step().key_is_down(glintfx::evdev_key_to_physical(k_evdev_a)));
    roster.leave(member);
}

// The window is open before the rate arrives (the keyboard can be plugged in after the game
// opened): the rate must reach it when it is announced, not only when a window is attached later.
GLINTFX_TEST(an_open_window_gets_a_rate_that_arrives_later) {
    input_step_roster roster;
    window_fact_delivery delivery(roster);
    const glintfx::platform::input_fact_sink sink = delivery.sink();

    window_state state;
    wayland_window_input window(state);
    input_step_member member{};
    member.context = &window;
    roster.join(member);

    sink.repeat_changed(sink.context, k_rate, gltfx_duration{k_delay_ms * k_millisecond});
    sink.deliver(sink.context, member.id, key_pressed(k_evdev_a));
    window.close_step(gltfx_time_point{0});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 0);
    window.close_step(gltfx_time_point{700 * k_millisecond});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 1);
    roster.leave(member);
}
