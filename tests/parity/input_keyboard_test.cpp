// SPDX-License-Identifier: AGPL-3.0-or-later
// tests/parity/input_keyboard_test.cpp - the keyboard promises both systems keep (section 6): the
// short tap (I4), two directions at once (I3), losing the focus cancels the key (I5), a Shift held
// across a focus change without a press (I6), and a window closed with a key down is not used after
// it is freed.

#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "input_common.hpp"

namespace {

using glintfx::gltfx_physical_key;
using glintfx::parity::driver_for_case;
using glintfx::parity::driver_release;
using glintfx::parity::in_a_window;
using glintfx::parity::step_until;

} // namespace

// True when the events of this step hold the press AND the release of `key`. The contract's case
// (input.hpp, "A SHORT TAP") is a press and a release inside ONE step: this is what proves it.
bool step_holds_press_and_release(const glintfx::gltfx_input &input, gltfx_physical_key key) {
    bool pressed = false;
    bool released = false;
    for (const auto &event : input.events()) {
        if (event.physical_key != key) {
            continue;
        }
        if (event.kind == glintfx::gltfx_input_event_kind::key_pressed) {
            pressed = true;
        }
        if (event.kind == glintfx::gltfx_input_event_kind::key_released) {
            released = true;
        }
    }
    return pressed && released;
}

// Sabotage (red): the step that closes forgets its presses, so key_presses_this_step is always
// zero. Sabotage (red): the pair is split across two steps, and the contract case is not exercised.
GLINTFX_TEST(a_short_tap_is_counted_and_not_down) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(in_a_window(
        *driver, *display, "GlintFx parity: tap",
        [&](auto &loop, auto &context, const auto &input) {
            // The press and the release leave the system as one pair, in one round trip.
            driver->tap(gltfx_physical_key::letter_d);
            std::uint32_t presses = 0;
            bool same_step = false;
            GLINTFX_CHECK(step_until(loop, context, [&] {
                const std::uint32_t pressed =
                    input.key_presses_this_step(gltfx_physical_key::letter_d);
                if (pressed == 0) {
                    return false;
                }
                // Stop at the first step with a press, and read the pair from THAT step only.
                presses += pressed;
                same_step = step_holds_press_and_release(input, gltfx_physical_key::letter_d);
                return true;
            }));
            if (!same_step) {
                std::fprintf(stderr, "a_short_tap_is_counted_and_not_down: pressão e soltura em "
                                     "passos diferentes: o caso do contrato não foi exercido\n");
            }
            GLINTFX_CHECK(same_step);
            GLINTFX_CHECK(presses == 1);
            GLINTFX_CHECK(!input.key_is_down(gltfx_physical_key::letter_d));
        }));
}

// Sabotage (red): key_is_down answers false for the second key while the first one is held.
GLINTFX_TEST(two_directions_are_down_at_the_same_time) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(in_a_window(*driver, *display, "GlintFx parity: two keys",
                              [&](auto &loop, auto &context, const auto &input) {
                                  driver->key(gltfx_physical_key::letter_d, true);
                                  driver->key(gltfx_physical_key::letter_s, true);
                                  GLINTFX_CHECK(step_until(loop, context, [&] {
                                      return input.key_is_down(gltfx_physical_key::letter_d) &&
                                             input.key_is_down(gltfx_physical_key::letter_s);
                                  }));
                              }));
}

// Sabotage (red): losing the focus does not cancel the held key, so it stays down in the first
// window.
GLINTFX_TEST(losing_the_focus_to_another_window_cancels_the_held_key) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(in_a_window(
        *driver, *display, "GlintFx parity: first",
        [&](auto &loop, auto &context, const auto &first) {
            driver->key(gltfx_physical_key::letter_d, true);
            GLINTFX_CHECK(step_until(
                loop, context, [&] { return first.key_is_down(gltfx_physical_key::letter_d); }));
            GLINTFX_CHECK(in_a_window(
                *driver, *display, "GlintFx parity: second", [&](auto &, auto &, const auto &) {
                    GLINTFX_CHECK(step_until(loop, context, [&] { return !first.has_focus(); }));
                    GLINTFX_CHECK(!first.key_is_down(gltfx_physical_key::letter_d));
                }));
        }));
}

// Sabotage (red): a window that gains the focus counts a Shift press for a Shift already down, so
// the count over every step since the second window opened is one, not zero.
GLINTFX_TEST(a_shift_held_across_a_focus_change_is_down_without_a_press) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(
        in_a_window(*driver, *display, "GlintFx parity: shift first",
                    [&](auto &loop, auto &context, const auto &first) {
                        driver->key(gltfx_physical_key::left_shift, true);
                        GLINTFX_CHECK(step_until(loop, context, [&] {
                            return first.key_is_down(gltfx_physical_key::left_shift);
                        }));
                        std::uint32_t presses_since_open = 0;
                        GLINTFX_CHECK(in_a_window(
                            *driver, *display, "GlintFx parity: shift second",
                            [&](auto &, auto &, const auto &second) {
                                GLINTFX_CHECK(second.key_is_down(gltfx_physical_key::left_shift));
                                GLINTFX_CHECK(second.held_modifiers().shift);
                            },
                            [&](const glintfx::gltfx_input &second) {
                                presses_since_open +=
                                    second.key_presses_this_step(gltfx_physical_key::left_shift);
                            }));
                        GLINTFX_CHECK(presses_since_open == 0);
                    }));
}

// Sabotage (red): the window keeps a use of its input after it is freed (the sanitizer leg reports
// it).
GLINTFX_TEST(a_window_closed_with_a_key_held_is_not_used_after_free) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(in_a_window(*driver, *display, "GlintFx parity: closed",
                              [&](auto &loop, auto &context, const auto &input) {
                                  driver->key(gltfx_physical_key::letter_s, true);
                                  GLINTFX_CHECK(step_until(loop, context, [&] {
                                      return input.key_is_down(gltfx_physical_key::letter_s);
                                  }));
                              }));
}
