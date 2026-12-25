// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_step.hpp"
#include "platform/input/physical_key_modifiers.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/window_keyboard.hpp"
#include "platform/win32/window_message.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// window_keyboard_test.cpp - WIN-INPUT atom 7 (P, pure). Joins atoms 4, 5 and 6 and gives the
// facts to the input step. Every system source is a fake: the keyboard, the queue peek, the
// message time and the virtual-key map.

namespace {

using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::input_step;
using glintfx::platform::key_state_reader;
using glintfx::platform::keyboard_sources;
using glintfx::platform::win32_window_message;
using glintfx::platform::window_keyboard;

struct fake_keyboard {
    bool down[256]{};
};

// NOLINTNEXTLINE(misc-const-correctness) reason: route callbacks take void*, not const
bool fake_is_down(void *context, int virtual_key) noexcept {
    const auto *keyboard = static_cast<const fake_keyboard *>(context);
    return virtual_key >= 0 && virtual_key < 256 && keyboard->down[virtual_key];
}

UINT fake_vk_to_vsc(UINT code, UINT map_type) noexcept {
    if (code == 0x41 && map_type == 4) {
        return 0x1E; // MAPVK_VK_TO_VSC_EX
    }
    if (code == VK_PRINT && map_type == 4) {
        return 0x37;
    }
    return 0;
}

bool no_next_message(HWND, MSG &) noexcept { return false; }

LONG zero_time() noexcept { return 0; }

LPARAM key_lparam(UINT scan, bool extended, bool repeat) {
    std::uint64_t bits = static_cast<std::uint64_t>(scan) << 16U;
    if (extended) {
        bits |= std::uint64_t{1} << 24U;
    }
    if (repeat) {
        bits |= std::uint64_t{1} << 30U;
    }
    return static_cast<LPARAM>(bits);
}

win32_window_message message(UINT msg, WPARAM wparam, LPARAM lparam) {
    return win32_window_message{nullptr, msg, wparam, lparam, 96};
}

keyboard_sources sources_for(const key_state_reader &keys) noexcept {
    return keyboard_sources{keys, &fake_vk_to_vsc, &no_next_message, &zero_time};
}

} // namespace

GLINTFX_TEST(a_key_press_becomes_a_pressed_fact) {
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, false)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_presses(gltfx_physical_key::letter_a), 1U);
}

GLINTFX_TEST(a_key_down_before_focus_is_not_delivered) {
    fake_keyboard keyboard{};
    keyboard.down[0x41] = true; // A was down when the window gained focus
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_SETFOCUS, 0, 0), gltfx_time_point{}));
    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, false)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_presses(gltfx_physical_key::letter_a), 0U);
}

GLINTFX_TEST(an_alt_gr_release_never_turns_the_fake_control_into_a_release_fact) {
    // The fake Control of AltGr was never delivered as a press, so its release is no fact.
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYUP, VK_CONTROL, key_lparam(0x1D, false, false)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::left_control), 0U);
}

GLINTFX_TEST(a_lost_release_of_an_ordinary_key_waits_for_the_size_loop_end) {
    // Only silent keys are checked at every step. An ordinary key is checked at the size-loop
    // end (WM_EXITSIZEMOVE, I14), so a release still queued never comes out of order.
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, false)),
                                 gltfx_time_point{}));
    handler.before_step_close(gltfx_time_point{});
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::letter_a), 0U);

    // The system says A is up and its release never came: the size-loop end recovers it.
    keyboard.down[0x41] = false;
    GLINTFX_CHECK(handler.handle(message(WM_EXITSIZEMOVE, 0, 0), gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::letter_a), 1U);
    GLINTFX_CHECK_EQ(step.key_canceled_releases(gltfx_physical_key::letter_a), 0U);
}

GLINTFX_TEST(a_key_released_with_the_window_menu_open_is_released_when_it_closes) {
    // The system menu (Alt+Space) runs its own loop: a release that arrives while it is open is
    // only seen when the loop ends (WM_EXITMENULOOP), the same recovery as the size loop.
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, false)),
                                 gltfx_time_point{}));
    handler.before_step_close(gltfx_time_point{});
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::letter_a), 0U);

    keyboard.down[0x41] = false;
    GLINTFX_CHECK(handler.handle(message(WM_EXITMENULOOP, 0, 0), gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::letter_a), 1U);
    GLINTFX_CHECK(!step.key_is_down(gltfx_physical_key::letter_a));
}

GLINTFX_TEST(print_screen_release_alone_gives_press_and_release) {
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYUP, VK_PRINT, key_lparam(0x37, true, false)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_presses(gltfx_physical_key::print_screen_key), 1U);
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::print_screen_key), 1U);
}

GLINTFX_TEST(both_shifts_released_give_two_releases) {
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, VK_LSHIFT, key_lparam(0x2A, false, false)),
                                 gltfx_time_point{}));
    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, VK_RSHIFT, key_lparam(0x36, false, false)),
                                 gltfx_time_point{}));
    GLINTFX_CHECK(handler.handle(message(WM_KEYUP, VK_LSHIFT, key_lparam(0x2A, false, false)),
                                 gltfx_time_point{}));
    GLINTFX_CHECK(handler.handle(message(WM_KEYUP, VK_RSHIFT, key_lparam(0x36, false, false)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::left_shift), 1U);
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::right_shift), 1U);
}

GLINTFX_TEST(a_super_release_taken_by_the_system_is_recovered) {
    // The Win key's release went to another window: the step close recovers it (silent key).
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, VK_LWIN, key_lparam(0x5B, true, false)),
                                 gltfx_time_point{}));
    keyboard.down[VK_LWIN] = false;
    handler.before_step_close(gltfx_time_point{});
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::left_super), 1U);
}

GLINTFX_TEST(print_screen_with_both_messages_gives_one_press) {
    // When the system sends both the press and the release, the press is counted once.
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, VK_SNAPSHOT, key_lparam(0x37, true, false)),
                                 gltfx_time_point{}));
    GLINTFX_CHECK(handler.handle(message(WM_KEYUP, VK_SNAPSHOT, key_lparam(0x37, true, false)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_presses(gltfx_physical_key::print_screen_key), 1U);
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::print_screen_key), 1U);
}

GLINTFX_TEST(language_keys_release_alone_gives_press_and_release) {
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYUP, VK_KANA, key_lparam(0xF2, false, false)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_presses(gltfx_physical_key::language_1), 1U);
    GLINTFX_CHECK_EQ(step.key_releases(gltfx_physical_key::language_1), 1U);
}

GLINTFX_TEST(a_held_key_repeat_is_one_repeat_and_no_second_press) {
    // T1 (I7): the first message is the press; the second carries the repeat bit (bit 30), which
    // the system sends while the key stays down. It is one repeat, never a second press.
    fake_keyboard keyboard{};
    keyboard.down[0x41] = true;
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, false)),
                                 gltfx_time_point{}));
    GLINTFX_CHECK(handler.handle(message(WM_KEYDOWN, 0x41, key_lparam(0x1E, false, true)),
                                 gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK_EQ(step.key_presses(gltfx_physical_key::letter_a), 1U);
    GLINTFX_CHECK_EQ(step.key_repeats(gltfx_physical_key::letter_a), 1U);
}

GLINTFX_TEST(a_right_shift_held_at_focus_is_down_on_its_own_side_with_no_press) {
    // T2 (I6): Shift on the right was already held when the window gained focus. It shows as
    // down, on the right side only, and no press is listed for it.
    fake_keyboard keyboard{};
    keyboard.down[VK_RSHIFT] = true;
    const key_state_reader keys{&keyboard, &fake_is_down};
    input_step step;
    window_keyboard handler{step, sources_for(keys)};

    GLINTFX_CHECK(handler.handle(message(WM_SETFOCUS, 0, 0), gltfx_time_point{}));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(step.key_is_down(gltfx_physical_key::right_shift));
    GLINTFX_CHECK(!step.key_is_down(gltfx_physical_key::left_shift));
    const auto right_bit = glintfx::modifier_bit(gltfx_physical_key::right_shift);
    const auto left_bit = glintfx::modifier_bit(gltfx_physical_key::left_shift);
    GLINTFX_CHECK(right_bit.has_value() && left_bit.has_value());
    GLINTFX_CHECK_EQ(step.held_modifiers() & *right_bit, *right_bit);
    GLINTFX_CHECK_EQ(step.held_modifiers() & *left_bit, 0U);
    GLINTFX_CHECK_EQ(step.key_presses(gltfx_physical_key::right_shift), 0U);
}

#endif // defined(_WIN32)
