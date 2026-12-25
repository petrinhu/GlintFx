// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_keyboard_test.cpp - the keyboard promises both systems keep (section 6): the
// short tap (I4), two directions at once (I3), losing the focus cancels the key (I5), a Shift held
// across a focus change without a press (I6), and a window closed with a key down is not used after
// it is freed.

#include <cstddef>
#include <cstdint>
#include <cstdio>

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

// The number of attempts at the short tap, fixed. The contract (input.hpp, "A SHORT TAP") is
// conditional: a press and a release inside ONE step when the protocol delivers both in one
// dispatch, and never duplicated, lost or reordered otherwise (GL-35). The product drains the
// socket before it closes a step, but the Wayland protocol does not promise that two keyboard
// events arrive in the same dispatch, so one attempt can split the pair. The case retries up to
// this count. When every attempt splits, the contract was never exercised, and the case fails
// (GL-40: no silent skip).
constexpr int k_tap_attempts = 5;

// What one step saw of one key, read where the step ends.
namespace {

struct tap_step {
    std::uint32_t presses = 0;
    std::uint32_t releases = 0;
    bool down = false;
    bool events_lost = false;
    std::size_t events = 0;
    std::int64_t press_sequence = -1;
    std::int64_t press_received_at = -1;
    std::int64_t release_sequence = -1;
    std::int64_t release_received_at = -1;
};

tap_step read_step(const glintfx::gltfx_input &input, gltfx_physical_key key) {
    tap_step step;
    step.presses = input.key_presses_this_step(key);
    step.releases = input.key_releases_this_step(key);
    step.down = input.key_is_down(key);
    step.events = input.events().size();
    for (const auto &event : input.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::events_lost) {
            step.events_lost = true;
        }
        if (event.physical_key != key) {
            continue;
        }
        if (event.kind == glintfx::gltfx_input_event_kind::key_pressed) {
            step.press_sequence = static_cast<std::int64_t>(event.sequence);
            step.press_received_at = event.received_at.ticks;
        }
        if (event.kind == glintfx::gltfx_input_event_kind::key_released) {
            step.release_sequence = static_cast<std::int64_t>(event.sequence);
            step.release_received_at = event.received_at.ticks;
        }
    }
    return step;
}

} // namespace

// Sabotage (red), i: the tap is a key(down), a step, and a key(up). The pair always splits, so no
// attempt exercises the case and the test fails after k_tap_attempts attempts.
// Sabotage (red), ii: the step that closes forgets its presses, so key_presses_this_step is always
// zero and no attempt ever finds its press.
GLINTFX_TEST(a_short_tap_is_counted_and_not_down) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    const auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(in_a_window(
        *driver, *display, "GlintFx parity: tap",
        [&](auto &loop, auto &context, const auto &input) {
            const gltfx_physical_key key = gltfx_physical_key::letter_d;
            int used = 0;
            bool exercised = false;
            for (int attempt = 1; attempt <= k_tap_attempts; ++attempt) {
                used = attempt;
                driver->tap(key);
                // The first step with a press: the pair is in it, or the release comes later.
                tap_step first;
                GLINTFX_CHECK(step_until(loop, context, [&] {
                    if (input.key_presses_this_step(key) == 0) {
                        return false;
                    }
                    first = read_step(input, key);
                    return true;
                }));
                static_cast<void>(std::fprintf(
                    stderr,
                    "MEASURED a_short_tap.attempt_%d presses=%u releases=%u key_is_down=%d "
                    "events=%zu events_lost=%d press_sequence=%lld press_received_at=%lld "
                    "release_sequence=%lld release_received_at=%lld\n",
                    attempt, first.presses, first.releases, first.down ? 1 : 0, first.events,
                    first.events_lost ? 1 : 0, static_cast<long long>(first.press_sequence),
                    static_cast<long long>(first.press_received_at),
                    static_cast<long long>(first.release_sequence),
                    static_cast<long long>(first.release_received_at)));
                if (first.releases == 1) {
                    // (A) The pair came in the same step: the contract's case, exercised.
                    GLINTFX_CHECK(first.presses == 1);
                    GLINTFX_CHECK(!first.down);
                    GLINTFX_CHECK(first.press_sequence < first.release_sequence);
                    exercised = true;
                    break;
                }
                // (B) The pair is split: the press is in this step, the release in a later one.
                GLINTFX_CHECK(first.presses == 1);
                GLINTFX_CHECK(first.down);
                tap_step total = first;
                GLINTFX_CHECK(step_until(loop, context, [&] {
                    const tap_step next = read_step(input, key);
                    total.presses += next.presses;
                    total.releases += next.releases;
                    total.events_lost = total.events_lost || next.events_lost;
                    if (next.releases == 0) {
                        return false;
                    }
                    total.release_sequence = next.release_sequence;
                    total.release_received_at = next.release_received_at;
                    return true;
                }));
                GLINTFX_CHECK(total.presses == 1);
                GLINTFX_CHECK(total.releases == 1);
                GLINTFX_CHECK(!total.events_lost);
                GLINTFX_CHECK(total.press_sequence < total.release_sequence);
                GLINTFX_CHECK(!input.key_is_down(key));
            }
            if (!exercised) {
                static_cast<void>(std::fprintf(
                    stderr, "MEASURED a_short_tap.attempts_used=%d exercised=0\n", used));
                static_cast<void>(std::fprintf(
                    stderr, "a_short_tap_is_counted_and_not_down: pressão e soltura em "
                            "passos diferentes: o caso do contrato não foi exercido\n"));
            } else {
                static_cast<void>(
                    std::fprintf(stderr, "MEASURED a_short_tap.attempts_used=%d\n", used));
            }
            GLINTFX_CHECK(exercised);
        }));
}

// Sabotage (red): key_is_down answers false for the second key while the first one is held.
GLINTFX_TEST(two_directions_are_down_at_the_same_time) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    const auto display = glintfx::parity::open_display_for_case();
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
    const auto display = glintfx::parity::open_display_for_case();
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
