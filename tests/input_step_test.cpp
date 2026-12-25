// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <span>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/input/input_step.hpp"
#include <glintfx/platform/input/input_event.hpp>

// input_step_test.cpp - atom 12 of INPUT-SEQUENCE-CORE, section 6.4 of ordem-nucleo.md, and the
// section 2.1 cases. The queries read the last close(); the list is events() at that close.

using glintfx::gltfx_input_event;
using glintfx::gltfx_input_event_kind;
using glintfx::gltfx_mouse_button;
using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::input_step;
using glintfx::key_slot;

namespace {

template <typename Enum> Enum raw_enum(std::uint16_t value) noexcept {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: unnamed numbers
    return static_cast<Enum>(value);
}

input_fact key(input_fact_kind kind, gltfx_physical_key which, std::uint32_t native = 0) {
    input_fact result{};
    result.kind = kind;
    result.key = which;
    result.native_code = native;
    return result;
}

input_fact button(input_fact_kind kind, std::uint16_t number, std::uint32_t native = 0) {
    input_fact result{};
    result.kind = kind;
    result.button = raw_enum<gltfx_mouse_button>(number);
    result.native_code = native;
    return result;
}

input_fact moved(float x, float y) {
    input_fact result{};
    result.kind = input_fact_kind::mouse_moved;
    result.pixel_position = {x, y};
    return result;
}

input_fact plain(input_fact_kind kind) {
    input_fact result{};
    result.kind = kind;
    return result;
}

struct probe_state {
    bool allow = true;
};

bool probe_answer(void *context, std::size_t) noexcept {
    return static_cast<probe_state *>(context)->allow;
}

std::size_t count_of(std::span<const gltfx_input_event> listed, gltfx_input_event_kind kind) {
    std::size_t total = 0;
    for (const gltfx_input_event &event : listed) {
        total += event.kind == kind ? 1 : 0;
    }
    return total;
}

input_fact with_wheel(float x, float y) {
    input_fact result{};
    result.kind = input_fact_kind::wheel_scrolled;
    result.wheel_notches = {x, y};
    return result;
}

input_fact with_logical(input_fact_kind kind, float x, float y) {
    input_fact result{};
    result.kind = kind;
    result.logical_position = {x, y};
    return result;
}

} // namespace

GLINTFX_TEST(two_quick_confirmations_give_count_two_never_three) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 2);
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 2);
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_pressed) == 2);
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_released) == 2);
}

GLINTFX_TEST(two_keys_pressed_in_one_step_are_both_down) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_b));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_is_down(gltfx_physical_key::letter_a));
    GLINTFX_CHECK(step.key_is_down(gltfx_physical_key::letter_b));
}

GLINTFX_TEST(state_and_counts_come_from_the_same_events_as_the_listing) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_b));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.events().size() == 2);
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_pressed) == 1);
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_released) == 0);
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_b) == 0);
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_is_down(gltfx_physical_key::letter_a));
}

GLINTFX_TEST(key_event_carries_the_last_mouse_position) {
    input_step step;
    step.apply(moved(30.0F, 40.0F));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.events().size() == 2);
    GLINTFX_CHECK(step.events().size() == 2 && step.events()[1].mouse_pixel_position.x == 30.0F);
    GLINTFX_CHECK(step.events().size() == 2 && step.events()[1].mouse_pixel_position.y == 40.0F);
}

GLINTFX_TEST(short_tap_gives_one_press_and_one_release_with_key_up) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(!step.key_is_down(gltfx_physical_key::letter_a));
}

GLINTFX_TEST(canceled_release_is_counted_in_both_counts) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(plain(input_fact_kind::focus_lost));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_canceled_releases(gltfx_physical_key::letter_a) == 1);
}

GLINTFX_TEST(recovered_release_is_not_canceled) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(plain(input_fact_kind::focus_lost));
    step.apply(plain(input_fact_kind::focus_gained));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 2);
    GLINTFX_CHECK(step.key_canceled_releases(gltfx_physical_key::letter_a) == 1);
}

GLINTFX_TEST(repeat_request_for_a_key_that_is_not_down_is_dropped) {
    input_step step;
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::letter_a) == 0);
    GLINTFX_CHECK(step.events().empty());
}

GLINTFX_TEST(two_repeat_requests_in_one_step_give_one_repeat) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_repeated) == 1);
}

GLINTFX_TEST(repeat_request_for_a_modifier_is_dropped) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::left_shift));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::left_shift));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.key_repeats(gltfx_physical_key::left_shift) == 0);
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_repeated) == 0);
}

GLINTFX_TEST(mouse_position_is_zero_before_the_first_entry) {
    input_step step;
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.mouse_pixel_position().x == 0.0F);
    GLINTFX_CHECK(step.mouse_pixel_position().y == 0.0F);
}

GLINTFX_TEST(three_keys_and_one_button_down_give_four_canceled_releases_before_focus_lost) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_b));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::left_shift));
    step.apply(button(input_fact_kind::mouse_button_pressed, 1, 0x110));
    step.apply(plain(input_fact_kind::focus_lost));
    step.close(gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = step.events();
    GLINTFX_CHECK(listed.size() == 9);
    GLINTFX_CHECK(listed.size() == 9 && listed[4].canceled &&
                  listed[4].physical_key == gltfx_physical_key::letter_a);
    GLINTFX_CHECK(listed.size() == 9 && listed[7].canceled &&
                  listed[7].mouse_button == static_cast<gltfx_mouse_button>(1));
    GLINTFX_CHECK(listed.size() == 9 && listed[8].kind == gltfx_input_event_kind::focus_lost);
    GLINTFX_CHECK(step.button_canceled_releases(static_cast<gltfx_mouse_button>(1)) == 1);
}

GLINTFX_TEST(losing_the_pointer_with_a_button_down_cancels_it_before_mouse_left) {
    input_step step;
    step.apply(button(input_fact_kind::mouse_button_pressed, 1, 0x110));
    step.apply(plain(input_fact_kind::mouse_left));
    step.close(gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = step.events();
    GLINTFX_CHECK(listed.size() == 3);
    GLINTFX_CHECK(listed.size() == 3 && listed[1].canceled);
    GLINTFX_CHECK(listed.size() == 3 && listed[2].kind == gltfx_input_event_kind::mouse_exited);
    GLINTFX_CHECK(step.button_canceled_releases(static_cast<gltfx_mouse_button>(1)) == 1);
}

GLINTFX_TEST(motion_never_merges_across_pointer_entered_or_pointer_left) {
    input_step step;
    step.apply(moved(1.0F, 1.0F));
    step.apply(plain(input_fact_kind::mouse_left));
    step.apply(moved(2.0F, 2.0F));
    step.close(gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = step.events();
    GLINTFX_CHECK(listed.size() == 3);
    GLINTFX_CHECK(listed.size() == 3 && listed[0].mouse_pixel_position.x == 1.0F);
    GLINTFX_CHECK(listed.size() == 3 && listed[1].kind == gltfx_input_event_kind::mouse_exited);
    GLINTFX_CHECK(listed.size() == 3 && listed[2].mouse_pixel_position.x == 2.0F);
}

GLINTFX_TEST(motion_never_merges_across_a_key_a_wheel_or_a_button_event) {
    input_step step;
    step.apply(moved(5.0F, 5.0F));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::left_shift));
    step.apply(moved(6.0F, 6.0F));
    step.close(gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = step.events();
    GLINTFX_CHECK(listed.size() == 3);
    GLINTFX_CHECK(listed.size() == 3 && listed[0].held_modifier_keys == 0);
    GLINTFX_CHECK(listed.size() == 3 && listed[1].held_modifier_keys == 0x02);
    GLINTFX_CHECK(listed.size() == 3 && listed[2].held_modifier_keys == 0x02);
}

GLINTFX_TEST(motion_never_merges_across_a_step_boundary) {
    input_step step;
    step.apply(moved(7.0F, 7.0F));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events().size() == 1 && step.events()[0].mouse_pixel_position.x == 7.0F);
    step.apply(moved(8.0F, 8.0F));
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events().size() == 1 && step.events()[0].mouse_pixel_position.x == 8.0F);
}

GLINTFX_TEST(two_unknown_keys_do_not_share_one_repeat) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::unknown, 0x20));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::unknown, 0x21));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::unknown, 0x20));
    step.apply(key(input_fact_kind::key_repeat_requested, gltfx_physical_key::unknown, 0x21));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_repeated) == 2);
}

GLINTFX_TEST(unknown_key_beyond_1024_is_listed_but_not_tracked) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::unknown, 2000));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::unknown, 2000));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(count_of(step.events(), gltfx_input_event_kind::key_pressed) == 2);
    GLINTFX_CHECK(!step.is_held_now(key_slot{gltfx_physical_key::unknown, 2000}));
}

GLINTFX_TEST(events_lost_fits_even_when_memory_is_denied) {
    probe_state probe;
    input_step step(&probe_answer, &probe);
    probe.allow = false;
    for (std::size_t i = 0; i < 600; ++i) {
        step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
        step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    }
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.events().size() == 257);
    GLINTFX_CHECK(!step.events().empty() &&
                  step.events().back().kind == gltfx_input_event_kind::events_lost);
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 600);
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 600);
}

GLINTFX_TEST(events_lost_is_listed_even_when_the_first_list_is_refused) {
    probe_state probe;
    probe.allow = false;
    input_step step(&probe_answer, &probe);
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events().size() == 1 &&
                  step.events()[0].kind == gltfx_input_event_kind::events_lost);
    GLINTFX_CHECK(step.key_presses(gltfx_physical_key::letter_a) == 1);
    GLINTFX_CHECK(step.key_releases(gltfx_physical_key::letter_a) == 1);
}

GLINTFX_TEST(an_event_between_two_closes_comes_out_in_the_next_step_and_the_closed_list_stays) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.close(gltfx_time_point{1});
    step.apply(key(input_fact_kind::key_released, gltfx_physical_key::letter_a));
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events().size() == 1 &&
                  step.events()[0].kind == gltfx_input_event_kind::key_pressed);
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events().size() == 1 &&
                  step.events()[0].kind == gltfx_input_event_kind::key_released);
}

GLINTFX_TEST(leaving_the_window_keeps_the_last_mouse_position) {
    input_step step;
    step.apply(moved(30.0F, 40.0F));
    input_fact left = plain(input_fact_kind::mouse_left);
    left.pixel_position = {0.0F, 0.0F};
    step.apply(left);
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.mouse_pixel_position().x == 30.0F);
    GLINTFX_CHECK(step.mouse_pixel_position().y == 40.0F);
}

GLINTFX_TEST(button_7_is_counted_and_down_until_released) {
    input_step step;
    step.apply(button(input_fact_kind::mouse_button_pressed, 7, 0x116));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.button_presses(raw_enum<gltfx_mouse_button>(7)) == 1);
    GLINTFX_CHECK(step.button_is_down(raw_enum<gltfx_mouse_button>(7)));
    step.apply(button(input_fact_kind::mouse_button_released, 7, 0x116));
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(step.button_releases(raw_enum<gltfx_mouse_button>(7)) == 1);
    GLINTFX_CHECK(!step.button_is_down(raw_enum<gltfx_mouse_button>(7)));
}

GLINTFX_TEST(has_focus_turns_on_at_focus_gained_and_off_at_focus_lost) {
    input_step step;
    step.apply(plain(input_fact_kind::focus_gained));
    GLINTFX_CHECK(!step.has_focus());
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.has_focus());
    step.apply(plain(input_fact_kind::focus_lost));
    GLINTFX_CHECK(step.has_focus());
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(!step.has_focus());
}

GLINTFX_TEST(held_modifiers_show_the_state_at_close) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::left_shift));
    GLINTFX_CHECK(step.held_modifiers() == 0);
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.held_modifiers() == 0x02);
}

GLINTFX_TEST(mouse_is_inside_window_turns_on_at_entered_and_off_at_left) {
    input_step step;
    step.apply(plain(input_fact_kind::mouse_entered));
    GLINTFX_CHECK(!step.mouse_is_inside_window());
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.mouse_is_inside_window());
    step.apply(plain(input_fact_kind::mouse_left));
    GLINTFX_CHECK(step.mouse_is_inside_window());
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(!step.mouse_is_inside_window());
}

GLINTFX_TEST(mouse_logical_position_is_published_at_close) {
    input_step step;
    step.apply(with_logical(input_fact_kind::mouse_moved, 10.0F, 20.0F));
    GLINTFX_CHECK(step.mouse_logical_position().x == 0.0F);
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.mouse_logical_position().x == 10.0F);
    GLINTFX_CHECK(step.mouse_logical_position().y == 20.0F);
}

GLINTFX_TEST(wheel_notches_this_step_sum_and_reset_at_close) {
    input_step step;
    step.apply(with_wheel(0.0F, 1.0F));
    step.apply(with_wheel(0.0F, 2.0F));
    GLINTFX_CHECK(step.wheel_notches_this_step().y == 0.0F);
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(step.wheel_notches_this_step().y == 3.0F);
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(step.wheel_notches_this_step().y == 0.0F);
}

GLINTFX_TEST(unknown_is_never_down_even_with_native_code_zero) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::unknown, 0));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(!step.key_is_down(gltfx_physical_key::unknown));
    step.apply(button(input_fact_kind::mouse_button_pressed, 0, 0));
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(!step.button_is_down(raw_enum<gltfx_mouse_button>(0)));
}

GLINTFX_TEST(a_button_above_32_is_neither_down_nor_counted) {
    input_step step;
    step.apply(button(input_fact_kind::mouse_button_pressed, 40, 0x200));
    step.close(gltfx_time_point{1});
    GLINTFX_CHECK(!step.button_is_down(raw_enum<gltfx_mouse_button>(40)));
    GLINTFX_CHECK(step.button_presses(raw_enum<gltfx_mouse_button>(40)) == 0);
}

GLINTFX_TEST(a_canceled_release_carries_the_modifiers_still_held) {
    input_step step;
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::left_shift));
    step.apply(key(input_fact_kind::key_pressed, gltfx_physical_key::letter_a));
    step.apply(plain(input_fact_kind::focus_lost));
    step.close(gltfx_time_point{1});
    std::uint8_t letter_a_bits = 0xFF;
    std::uint8_t shift_bits = 0xFF;
    for (const gltfx_input_event &event : step.events()) {
        if (event.kind != gltfx_input_event_kind::key_released) {
            continue;
        }
        if (event.physical_key == gltfx_physical_key::letter_a) {
            letter_a_bits = event.held_modifier_keys;
        }
        if (event.physical_key == gltfx_physical_key::left_shift) {
            shift_bits = event.held_modifier_keys;
        }
    }
    GLINTFX_CHECK(letter_a_bits == 0x02);
    GLINTFX_CHECK(shift_bits == 0x00);
}

GLINTFX_TEST(a_field_its_kind_does_not_list_is_zero) {
    // Every fact carries every field; each event keeps only the fields its kind lists
    // (input_event.hpp).
    input_step step;
    input_fact move{};
    move.kind = glintfx::input_fact_kind::mouse_moved;
    move.key = gltfx_physical_key::letter_a;
    move.button = gltfx_mouse_button::left;
    move.native_code = 77;
    move.wheel_notches.x = 1.0F;
    move.received_at = gltfx_time_point{1};
    move.canceled = true;
    input_fact press = move;
    press.kind = glintfx::input_fact_kind::key_pressed;
    input_fact wheel = move;
    wheel.kind = glintfx::input_fact_kind::wheel_scrolled;
    step.apply(move);
    step.apply(press);
    step.apply(wheel);
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(step.events().size() == 3);
    if (step.events().size() == 3) {
        const gltfx_input_event &moved_event = step.events()[0];
        GLINTFX_CHECK(moved_event.physical_key == gltfx_physical_key::unknown);
        GLINTFX_CHECK(moved_event.native_code == 0);
        GLINTFX_CHECK(moved_event.mouse_button == gltfx_mouse_button::none);
        GLINTFX_CHECK(moved_event.wheel_notches.x == 0.0F);
        GLINTFX_CHECK(!moved_event.canceled);
        const gltfx_input_event &pressed_event = step.events()[1];
        GLINTFX_CHECK(pressed_event.physical_key == gltfx_physical_key::letter_a);
        GLINTFX_CHECK(pressed_event.native_code == 77);
        GLINTFX_CHECK(pressed_event.mouse_button == gltfx_mouse_button::none);
        GLINTFX_CHECK(pressed_event.wheel_notches.x == 0.0F);
        GLINTFX_CHECK(!pressed_event.canceled);
        const gltfx_input_event &wheel_event = step.events()[2];
        GLINTFX_CHECK(wheel_event.physical_key == gltfx_physical_key::unknown);
        GLINTFX_CHECK(wheel_event.native_code == 0);
        GLINTFX_CHECK(wheel_event.mouse_button == gltfx_mouse_button::none);
        GLINTFX_CHECK(wheel_event.wheel_notches.x == 1.0F);
        GLINTFX_CHECK(!wheel_event.canceled);
    }
}

GLINTFX_TEST(a_mouse_event_without_focus_has_no_modifiers) {
    // The window has no focus, so no key is held: a fact that carries modifier bits must not
    // give the event any. Born green: the step already reads the held state, this case pins it.
    input_step step;
    input_fact pressed{};
    pressed.kind = glintfx::input_fact_kind::mouse_button_pressed;
    pressed.button = gltfx_mouse_button::left;
    pressed.modifier_bits = 0x05;
    pressed.received_at = gltfx_time_point{1};
    step.apply(pressed);
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events().size() == 1 && step.events()[0].held_modifier_keys == 0);
}

GLINTFX_TEST(a_click_without_focus_is_listed) {
    // I13 (plan, sec. 2.1): a click that the system delivers while the window has no keyboard
    // focus is the library's to list, not to drop. The press and the release both come, in that
    // order, neither canceled, and the button stays down between them. On the KWin of this image
    // focus_gained arrives before the press, so the container case cannot show a click with no
    // focus; this unit case, with the fact delivered by the handler, is what proves the discard
    // does not happen.
    input_step step;
    input_fact pressed{};
    pressed.kind = input_fact_kind::mouse_button_pressed;
    pressed.button = gltfx_mouse_button::left;
    pressed.received_at = gltfx_time_point{1};
    step.apply(pressed);
    step.close(gltfx_time_point{2});
    GLINTFX_CHECK(!step.has_focus());
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events()[0].kind == gltfx_input_event_kind::mouse_button_pressed);
    GLINTFX_CHECK(step.events()[0].mouse_button == gltfx_mouse_button::left);
    GLINTFX_CHECK(!step.events()[0].canceled);
    GLINTFX_CHECK(step.button_presses(gltfx_mouse_button::left) == 1);
    GLINTFX_CHECK(step.button_is_down(gltfx_mouse_button::left));

    input_fact released{};
    released.kind = input_fact_kind::mouse_button_released;
    released.button = gltfx_mouse_button::left;
    released.received_at = gltfx_time_point{3};
    step.apply(released);
    step.close(gltfx_time_point{4});
    GLINTFX_CHECK(step.events().size() == 1);
    GLINTFX_CHECK(step.events()[0].kind == gltfx_input_event_kind::mouse_button_released);
    GLINTFX_CHECK(step.events()[0].mouse_button == gltfx_mouse_button::left);
    GLINTFX_CHECK(!step.events()[0].canceled);
    GLINTFX_CHECK(step.button_releases(gltfx_mouse_button::left) == 1);
    GLINTFX_CHECK(step.button_canceled_releases(gltfx_mouse_button::left) == 0);
    GLINTFX_CHECK(!step.button_is_down(gltfx_mouse_button::left));
}
