// SPDX-License-Identifier: AGPL-3.0-or-later
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/input/input_step.hpp"

// input_step_test.cpp - atom 12 of INPUT-SEQUENCE-CORE. Cases from ordem-nucleo.md section 2.1
// (input_step_test) and the core promises the step decides by itself: I3, I4, I5 (counts), I7
// (repeat filter) and I17 (zero position before the first entry). Promises that depend on the
// adapter's real signal (I6 and I9 on Windows, I13, I14) are not decided here and are declared.

using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::input_step;

namespace {

input_fact fact(input_fact_kind kind, gltfx_physical_key key) {
    input_fact result{};
    result.kind = kind;
    result.key = key;
    return result;
}

input_fact moved_to(float x, float y) {
    input_fact result{};
    result.kind = input_fact_kind::mouse_moved;
    result.pixel_position = {x, y};
    return result;
}

} // namespace

GLINTFX_TEST(two_quick_confirmations_give_count_two_never_three) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 2);
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 2);
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::letter_a) == 1);
}

GLINTFX_TEST(two_keys_pressed_in_one_step_are_both_down) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_b));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_is_down(gltfx_physical_key::letter_a));
    GLINTFX_CHECK(step.key_is_down(gltfx_physical_key::letter_b));
}

GLINTFX_TEST(state_and_counts_come_from_the_same_events_as_the_listing) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_is_down(gltfx_physical_key::letter_a));
}

GLINTFX_TEST(key_event_carries_the_last_mouse_position) {
    input_step step;
    step.apply(moved_to(30.0F, 40.0F));
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    const glintfx::event_draft draft =
        step.stamp(fact(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    GLINTFX_CHECK(draft.mouse_pixel_position.x == 30.0F);
    GLINTFX_CHECK(draft.mouse_pixel_position.y == 40.0F);
}

GLINTFX_TEST(short_tap_gives_one_press_and_one_release_with_key_up) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(!step.key_is_down(gltfx_physical_key::letter_a));
}

GLINTFX_TEST(canceled_release_is_counted_in_both_counts) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::focus_lost, gltfx_physical_key::unknown));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_canceled_releases(gltfx_physical_key::letter_a) == 1);
}

GLINTFX_TEST(recovered_release_is_not_canceled) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::focus_lost, gltfx_physical_key::unknown));
    step.apply(fact(input_fact_kind::focus_gained, gltfx_physical_key::unknown));
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 2);
    GLINTFX_CHECK(step.key_canceled_releases(gltfx_physical_key::letter_a) == 1);
}

GLINTFX_TEST(repeat_request_for_a_key_that_is_not_down_is_dropped) {
    input_step step;
    step.apply(fact(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::letter_a) == 0);
}

GLINTFX_TEST(two_repeat_requests_in_one_step_give_one_repeat) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.apply(fact(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::letter_a) == 1);
}

GLINTFX_TEST(repeat_request_for_a_modifier_is_dropped) {
    input_step step;
    step.apply(fact(input_fact_kind::key_pressed, gltfx_physical_key::left_shift));
    step.apply(fact(input_fact_kind::key_repeat_requested, gltfx_physical_key::left_shift));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::left_shift) == 0);
}

GLINTFX_TEST(mouse_position_is_zero_before_the_first_entry) {
    input_step step;
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.mouse_pixel_position().x == 0.0F);
    GLINTFX_CHECK(step.mouse_pixel_position().y == 0.0F);
}
