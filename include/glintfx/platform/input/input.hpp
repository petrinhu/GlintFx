// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/export.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/input.hpp - the keyboard and the mouse of one window. gltfx_window::input()
// (platform/window/window.hpp) gives it.
//
// WHAT TO READ. The state (key_is_down(), the positions) is what was true at the END of the step:
// use it to walk and to point. The counts say how many times something happened in the step: use
// them for a jump or for a choice in a menu. The events say in which order it happened, and where
// the mouse and the modifiers were each time: use them to drag and drop and for shortcuts. The
// state and the counts are made from the same events.
// Proved by: input_step_test (the state and the counts against the list of the same step).
//
// WHEN THE ANSWERS CHANGE. Every query below answers about the last CLOSED step, and nothing here
// changes between two closes, except mouse_button_count(), which asks the system when you call it.
//   A window with an open gltfx_loop closes its step once, at the end of that loop's own step(),
//   and nowhere else: while nobody calls that step(), the answers stay the same.
//   A window without one closes once per step() of another window's loop on the same display, and
//   once per gltfx_display::pump_events() you call. When that is more than once per frame (two
//   loops, or two pumps), read the input after each one: the next close replaces the counts and
//   the events.
// What arrives between two closes waits for the next one. A step() that fails closes nothing.
// Proved by: input_step_roster_test (which windows close, with and without a loop).
// Proved by: loop_engine_test (once per step, after its last pump, and not when it fails).
// Proved by: input_parity_test (two windows on a real system).
//
// ORDER. Each event arrives once, in the order this library received it, and run() hands every
// event of the step to on_event before it calls on_frame.
// Proved by: input_event_sequence_test (the list) and loop_engine_test (on_event, then on_frame).
//
// A SHORT TAP. A key pressed and released inside one step is not down at its end, and is still
// counted: ask for `key_is_down(k) || key_presses_this_step(k) > 0`.
// Proved by: input_step_test and input_parity_test (one press, one release, and the key up).
//
// DRAG AND DROP. Follow the events. Each one has the place of the mouse at its own moment; the
// queries have only the last place of the step.
//   for (const gltfx_input_event &event : window.input().events()) {
//       if (event.kind == gltfx_input_event_kind::events_lost) { put_back(); }
//       if (event.mouse_button != gltfx_mouse_button::left) { continue; }
//       if (event.kind == gltfx_input_event_kind::mouse_button_pressed) {
//           grab(event.mouse_pixel_position);
//       }
//       if (event.kind == gltfx_input_event_kind::mouse_button_released) {
//           if (event.canceled) { put_back(); } else { drop(event.mouse_pixel_position); }
//       }
//   }
// On events_lost the release can be one of the events that are missing, so the piece goes back.
// With nothing in the hand, put_back() and drop() must do nothing: a click on an empty place gets
// there.
// LETTING GO, OR LOSING IT. The counts tell the two apart, without the place and the order:
// `mouse_button_releases_this_step(b) > mouse_button_canceled_releases_this_step(b)` is the user
// letting go. Otherwise, `mouse_button_canceled_releases_this_step(b) > 0` means it was canceled.
// Proved by: input_step_test (a canceled release is in both counts, a real one in the first only).
//
// GAINING AND LOSING THE KEYBOARD. When the window loses it, every key and every button held is
// released first, with canceled = true, and focus_lost comes after. When the window gains it,
// Shift, Ctrl, Alt and Super already held are down from focus_gained on, with no press; any other
// key already held is ignored until the user lets it go and presses it again. So presses and
// releases may not pair: ask key_is_down(), and do not keep your own list of held keys.
// Proved by: focus_transition_test and input_parity_test (a key and a Shift held across it).
//
// KEY REPEAT. While a key is held, key_repeated comes at the rate the user chose in the system, at
// most once per key in a step, and never for a modifier. With several keys held, count on it only
// for the last one pressed. It is not counted as a press: to walk, ask key_is_down().
// Proved by: key_repeat_schedule_test (once per step, never a modifier, the last key pressed).
//
// MOVES in a row may arrive as one, with the exact last position. While a button pressed inside is
// held, the mouse is followed outside the window too: its position can be negative, and
// mouse_exited comes only after the last release.
// Proved by: motion_coalescer_test (never across another event, nor across the end of the step).
// Proved by: `mouse_left_waits_for_the_last_release`,
// `a_drag_out_of_the_window_keeps_the_mouse_inside_until_released`.
//
// THE CLICK THAT BRINGS THE WINDOW TO THE FRONT arrives like any other when the system sends it (in
// some systems the user chooses), before or after focus_gained. The mouse does not wait for the
// keyboard: it enters, moves, clicks and exits with has_focus() false too. Without the focus the
// window does not know the modifiers: Ctrl held during such a click or wheel shows as not held.
// Proved by: `a_click_without_focus_is_listed`, `a_mouse_event_without_focus_has_no_modifiers`.
//
// MOVING OR RESIZING THE WINDOW. On Windows, neither this nor opening the menu of the window leaves
// a key stuck: a release lost meanwhile comes at the end. There, step() and pump_events() may not
// return while the user does it (P1, platform/loop/loop.hpp). On Linux, some desktops (KDE Plasma
// is one) do not tell the window about a key let go during the move: key_is_down() stays true until
// that key is pressed and let go again, or the window loses the keyboard. That first press may not
// arrive. The library cannot see the difference, and does not guess.
// Proved on Windows by: window_keyboard_test (a release lost in the move, or in the menu, comes at
// its end).
//
// TWO LIMITS ON WINDOWS. AltGr already held when the window gains the keyboard may show
// left_control down too, until AltGr is let go. Shift held while a number of the keypad is pressed,
// with Num Lock on, may give a release of Shift, and then a press, that the user did not make.
//
// FIXED STEP. Read the counts once in on_frame, keep the answer, and let the first fixed step use
// it. Read inside the fixed step, they vanish with zero steps and double with two.
//   if (input.key_presses_this_step(gltfx_physical_key::space_key) > 0) { jump_asked = true; }
//   const gltfx_fixed_step_result fixed = gltfx_fixed_step_accumulate(physics, tick.elapsed);
//   for (std::uint32_t i = 0; i < fixed.steps; ++i) {
//       if (jump_asked) { jump(); jump_asked = false; }
//       simulate();
//   }
//
// ONE THREAD. Open the window, call step() or pump_events(), and read the input, all from the same
// thread. A step that closes replaces the answers and the list while another thread may be reading
// them, and on Windows the input of a window goes only to the thread that opened it. To use the
// input elsewhere, copy the events (they are plain values) and hand over the copy.

namespace glintfx {

struct input_impl;
class gltfx_input;

// Lets this library build a gltfx_input, and nobody else: make() is declared here and defined only
// inside the library, never exported (why: display_internal_access, platform/window/display.hpp).
struct input_internal_access {
    [[nodiscard]] static gltfx_input make(input_impl *impl) noexcept;
};

// The keyboard and the mouse of one window, as they were when its last step closed. Owned by the
// window: the reference stays good when the window is moved, and ends when the window is destroyed
// or replaced by another one (gltfx_window::input(), platform/window/window.hpp).
// A window opens without a keyboard and without a mouse too: nothing is down, nothing is counted.
// `unknown`, `none` and any value that no key and no button has answer false or zero. Buttons 6 to
// 32 have no name and are answered like the others: static_cast<gltfx_mouse_button>(6).
// Proved by: `values_outside_the_lists_answer_false_or_zero`, `input_survives_moving_the_window`.
// Proved by: `a_display_without_a_seat_opens_a_window` (Linux).
class gltfx_input {
  public:
    gltfx_input(const gltfx_input &) = delete;
    gltfx_input &operator=(const gltfx_input &) = delete;

    // Whether keys come to this window. Without a keyboard it stays false on Linux. To pause when
    // the user leaves the window, ask gltfx_window::state(gltfx_window_state_bit::active): whether
    // the system shows the window as the one in use.
    [[nodiscard]] GLINTFX_API bool has_focus() const noexcept;

    // The state at the END of the step. A key pressed and released inside one step is not down, and
    // its press is still counted: ask for both when a short tap must not be missed.
    [[nodiscard]] GLINTFX_API bool key_is_down(gltfx_physical_key key) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    key_presses_this_step(gltfx_physical_key key) const noexcept;
    // Every release, canceled ones included. The second answers how many of them were canceled.
    [[nodiscard]] GLINTFX_API std::uint32_t
    key_releases_this_step(gltfx_physical_key key) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    key_canceled_releases_this_step(gltfx_physical_key key) const noexcept;
    // At the END of the step too. For a shortcut, ask gltfx_held_modifiers_of() on the event of the
    // key: Ctrl can be up again by now.
    [[nodiscard]] GLINTFX_API gltfx_held_modifiers held_modifiers() const noexcept;

    [[nodiscard]] GLINTFX_API bool mouse_button_is_down(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_presses_this_step(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_releases_this_step(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t
    mouse_button_canceled_releases_this_step(gltfx_mouse_button button) const noexcept;
    // How many buttons the mouse has; 0 is "no mouse". Refused with `unsupported` where the system
    // does not say, which is every Wayland system: that is not "no mouse". Asked to the system at
    // each call, not at the close of the step.
    // Proved by: `button_count_is_refused_on_wayland`, `button_count_zero_is_no_mouse` and
    // `button_count_follows_the_system_at_each_call`.
    [[nodiscard]] GLINTFX_API gltfx_rslt<std::uint32_t> mouse_button_count() const noexcept;

    // Stays true while a button pressed inside is held, even with the mouse outside.
    [[nodiscard]] GLINTFX_API bool mouse_is_inside_window() const noexcept;
    // The last position known, at the END of the step; (0, 0) before the mouse first enters. The
    // place of a click is in its event.
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen mouse_pixel_position() const noexcept;
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen mouse_logical_position() const noexcept;
    // The sum of the step, in notches, with fractions (wheel_notches, input_event.hpp). Promised
    // only while the window has the keyboard focus and the mouse is over it; in any other case the
    // system decides whether the wheel comes here.
    // Proved by: `the_wheel_with_focus_and_the_mouse_over_the_window_is_listed`,
    // `wheel_away_from_the_user_is_positive`.
    [[nodiscard]] GLINTFX_API gltfx_vec2_screen wheel_notches_this_step() const noexcept;

    // The events of the step, in the order they were received. The library owns this memory, and it
    // is good until the next step closes: copy the events you keep, and never keep the list.
    [[nodiscard]] GLINTFX_API std::span<const gltfx_input_event> events() const noexcept;

  private:
    friend struct input_internal_access;
    explicit gltfx_input(input_impl *impl) noexcept : m_impl(impl) {}

    input_impl *m_impl = nullptr;
};

} // namespace glintfx
