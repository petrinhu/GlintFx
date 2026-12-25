// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <glintfx/core/time.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/evdev_key_usage.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/wayland/window_input.hpp"
#include "platform/window/window_state.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// wayland_window_input_test.cpp - WL-KEYBOARD atom 6 (ordem-wl-entrada.md section 2.1, rules 6
// and 9, and the test table of section 3). No protocol: the facts are built by hand, and the
// clock is the one the step reads, so the repeat is driven by close_step's own time argument.

namespace {

using glintfx::gltfx_duration;
using glintfx::gltfx_time_point;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::platform::wayland_window_input;
using glintfx::platform::window_state;

constexpr std::uint32_t k_evdev_a = 30;
constexpr std::uint32_t k_evdev_left_shift = 42;
constexpr std::int64_t k_millisecond = 1000000;
constexpr std::int64_t k_delay_ms = 600;
constexpr std::uint32_t k_rate = 25;

input_fact key_fact(input_fact_kind kind, std::uint32_t code, std::int64_t at_ms) {
    input_fact fact{};
    fact.kind = kind;
    fact.native_code = code;
    fact.key = glintfx::evdev_key_to_physical(static_cast<std::uint16_t>(code));
    fact.received_at = gltfx_time_point{at_ms * k_millisecond};
    return fact;
}

input_fact motion(float x, float y) {
    input_fact fact{};
    fact.kind = input_fact_kind::mouse_moved;
    fact.logical_position = glintfx::gltfx_vec2_screen{.x = x, .y = y};
    fact.received_at = gltfx_time_point{0};
    return fact;
}

} // namespace

GLINTFX_TEST(the_pixel_position_is_the_logical_position_times_the_size_ratio) {
    window_state state;
    state.apply_logical_size(100, 100);
    state.apply_buffer_scale(2); // pixel size is logical times the buffer scale: 200
    wayland_window_input window(state);
    window.apply(motion(10.0F, 20.0F));
    window.close_step(gltfx_time_point{0});
    GLINTFX_CHECK(window.step().mouse_pixel_position().x == 20.0F);
    GLINTFX_CHECK(window.step().mouse_pixel_position().y == 40.0F);
}

GLINTFX_TEST(a_zero_logical_size_gives_the_identity_ratio) {
    window_state state; // not configured yet: logical and pixel sizes are both zero
    wayland_window_input window(state);
    window.apply(motion(7.0F, 9.0F));
    window.close_step(gltfx_time_point{0});
    GLINTFX_CHECK(window.step().mouse_pixel_position().x == 7.0F);
    GLINTFX_CHECK(window.step().mouse_pixel_position().y == 9.0F);
}

GLINTFX_TEST(a_held_key_repeats_once_the_delay_has_passed) {
    window_state state;
    wayland_window_input window(state);
    window.configure_repeat(k_rate, gltfx_duration{k_delay_ms * k_millisecond});
    window.apply(key_fact(input_fact_kind::key_pressed, k_evdev_a, 0));
    window.close_step(gltfx_time_point{0});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 0);
    window.close_step(gltfx_time_point{700 * k_millisecond});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 1);
}

GLINTFX_TEST(a_modifier_is_not_repeated) {
    window_state state;
    wayland_window_input window(state);
    window.configure_repeat(k_rate, gltfx_duration{k_delay_ms * k_millisecond});
    window.apply(key_fact(input_fact_kind::key_pressed, k_evdev_left_shift, 0));
    window.close_step(gltfx_time_point{700 * k_millisecond});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_left_shift)) ==
                  0);
}

GLINTFX_TEST(a_release_stops_the_repeat) {
    window_state state;
    wayland_window_input window(state);
    window.configure_repeat(k_rate, gltfx_duration{k_delay_ms * k_millisecond});
    window.apply(key_fact(input_fact_kind::key_pressed, k_evdev_a, 0));
    window.apply(key_fact(input_fact_kind::key_released, k_evdev_a, 100));
    window.close_step(gltfx_time_point{700 * k_millisecond});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 0);
}

GLINTFX_TEST(a_focus_loss_stops_the_repeat) {
    window_state state;
    wayland_window_input window(state);
    window.configure_repeat(k_rate, gltfx_duration{k_delay_ms * k_millisecond});
    window.apply(key_fact(input_fact_kind::key_pressed, k_evdev_a, 0));
    input_fact lost{};
    lost.kind = input_fact_kind::focus_lost;
    lost.received_at = gltfx_time_point{100 * k_millisecond};
    window.apply(lost);
    window.close_step(gltfx_time_point{700 * k_millisecond});
    GLINTFX_CHECK(window.step().key_repeats(glintfx::evdev_key_to_physical(k_evdev_a)) == 0);
}

GLINTFX_TEST(releasing_another_unnamed_key_does_not_stop_the_repeat) {
    // Codes 500 and 501 have no physical key: both are unknown, and only their native codes
    // tell them apart. The repeat is for the last pressed (501); releasing 500 leaves it alone.
    constexpr std::uint32_t k_unnamed_a = 500;
    constexpr std::uint32_t k_unnamed_b = 501;
    window_state state;
    wayland_window_input window(state);
    window.configure_repeat(k_rate, gltfx_duration{k_delay_ms * k_millisecond});
    window.apply(key_fact(input_fact_kind::key_pressed, k_unnamed_a, 0));
    window.apply(key_fact(input_fact_kind::key_pressed, k_unnamed_b, 10));
    window.apply(key_fact(input_fact_kind::key_released, k_unnamed_a, 20));
    window.close_step(gltfx_time_point{700 * k_millisecond});
    bool repeated_b = false;
    for (const auto &event : window.step().events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::key_repeated &&
            event.native_code == k_unnamed_b) {
            repeated_b = true;
        }
    }
    GLINTFX_CHECK(repeated_b);
}
