// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_slot.hpp"
#include "platform/input/key_repeat_schedule.hpp"
#include <glintfx/core/time.hpp>

// key_repeat_schedule_test.cpp - atom 10 of INPUT-SEQUENCE-CORE: promises I7 and K1, and the
// I11 requirement of the atom row (two unknown keys never confuse each other). Times are in
// milliseconds here, converted to the library's nanosecond ticks.

using glintfx::gltfx_duration;
using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::key_repeat_schedule;
using glintfx::key_slot;

namespace {

constexpr std::int64_t kNanosPerMilli = 1000000;

gltfx_time_point at_ms(std::int64_t milliseconds) {
    return gltfx_time_point{milliseconds * kNanosPerMilli};
}

gltfx_duration delay_ms(std::int64_t milliseconds) {
    return gltfx_duration{milliseconds * kNanosPerMilli};
}

std::optional<key_slot> due_at(key_repeat_schedule &schedule, std::int64_t milliseconds) {
    return schedule.due(at_ms(milliseconds));
}

} // namespace

GLINTFX_TEST(repeat_request_for_a_key_that_is_not_down_is_dropped) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    schedule.key_released(key_slot{gltfx_physical_key::letter_a, 0});
    GLINTFX_CHECK(!due_at(schedule, 5000).has_value());
}

GLINTFX_TEST(two_repeat_requests_in_one_step_give_one_repeat) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    GLINTFX_CHECK(due_at(schedule, 500).has_value());
    GLINTFX_CHECK(!due_at(schedule, 500).has_value());
}

GLINTFX_TEST(repeat_request_for_a_modifier_is_dropped) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::left_shift, 0}, at_ms(0));
    GLINTFX_CHECK(!due_at(schedule, 5000).has_value());
}

GLINTFX_TEST(next_due_is_the_first_multiple_of_the_interval_after_now) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    GLINTFX_CHECK(due_at(schedule, 730).has_value());
    GLINTFX_CHECK(!due_at(schedule, 799).has_value());
    GLINTFX_CHECK(due_at(schedule, 800).has_value());
}

GLINTFX_TEST(after_five_seconds_stopped_exactly_one_repeat_is_due) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    GLINTFX_CHECK(due_at(schedule, 5000).has_value());
    GLINTFX_CHECK(!due_at(schedule, 5000).has_value());
    GLINTFX_CHECK(!due_at(schedule, 5099).has_value());
    GLINTFX_CHECK(due_at(schedule, 5100).has_value());
}

GLINTFX_TEST(changing_the_rate_keeps_the_origin) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    GLINTFX_CHECK(due_at(schedule, 500).has_value());
    schedule.configure(20, delay_ms(500));
    GLINTFX_CHECK(!due_at(schedule, 549).has_value());
    GLINTFX_CHECK(due_at(schedule, 550).has_value());
}

GLINTFX_TEST(rate_zero_turns_repeat_off) {
    key_repeat_schedule schedule;
    schedule.configure(0, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    GLINTFX_CHECK(!due_at(schedule, 5000).has_value());
}

GLINTFX_TEST(releasing_the_last_key_stops_repeat) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_b, 0}, at_ms(100));
    schedule.key_released(key_slot{gltfx_physical_key::letter_b, 0});
    GLINTFX_CHECK(!due_at(schedule, 5000).has_value());
}

GLINTFX_TEST(only_the_last_pressed_key_repeats) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_a, 0}, at_ms(0));
    schedule.key_pressed(key_slot{gltfx_physical_key::letter_b, 0}, at_ms(100));
    // b went down at 100 ms, so its first repeat is due at 100 + 500 = 600 ms (K1), not at 500.
    GLINTFX_CHECK(!due_at(schedule, 500).has_value());
    const std::optional<key_slot> repeated = due_at(schedule, 600);
    GLINTFX_CHECK(repeated.has_value());
    GLINTFX_CHECK(repeated.has_value() && repeated->key == gltfx_physical_key::letter_b);
}

GLINTFX_TEST(two_unknown_keys_do_not_confuse_each_other) {
    key_repeat_schedule schedule;
    schedule.configure(10, delay_ms(500));
    schedule.key_pressed(key_slot{gltfx_physical_key::unknown, 0x20}, at_ms(0));
    schedule.key_pressed(key_slot{gltfx_physical_key::unknown, 0x21}, at_ms(100));
    schedule.key_released(key_slot{gltfx_physical_key::unknown, 0x20});
    const std::optional<key_slot> repeated = due_at(schedule, 5000);
    GLINTFX_CHECK(repeated.has_value());
    GLINTFX_CHECK(repeated.has_value() && repeated->native_code == 0x21);
}
