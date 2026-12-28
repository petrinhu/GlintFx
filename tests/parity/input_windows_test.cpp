// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_windows_test.cpp - windows of one display. Each window gets only its own
// input, and the rule of the closes holds between them: a window with a loop closes only at its own
// step (I1); a window without a loop closes once per foreign step, and once per pump_events (I1,
// sem laço); and the input reference taken before a window is moved stays good after the move.

#include <chrono>
#include <cstdint>
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "input_common.hpp"

namespace {

using glintfx::gltfx_physical_key;
using glintfx::gltfx_window_desc;
using glintfx::parity::driver_for_case;
using glintfx::parity::driver_release;
using glintfx::parity::in_a_window;
using glintfx::parity::report_error;
using glintfx::parity::step_until;

// A window without a loop: it presents its own frame, and its input closes once per pump or per
// step of another loop on the same display.
struct bare_window {
    glintfx::gltfx_window window;
    glintfx::gltfx_gl_context context;
};

std::optional<bare_window> open_bare_window(glintfx::gltfx_display &display,
                                            std::string_view title) {
    auto window = glintfx::gltfx_window::open(
        display, gltfx_window_desc{.title = title,
                                   .application_id = "org.glintfx.tests.parity",
                                   .logical_size = {.width = 640, .height = 480}});
    if (window.has_error()) {
        report_error("bare window", window.err());
        return std::nullopt;
    }
    auto context =
        glintfx::gltfx_gl_context::open(window.value(), glintfx::gltfx_gl_context_desc{});
    if (context.has_error()) {
        report_error("bare context", context.err());
        return std::nullopt;
    }
    bare_window made{std::move(window.value()), std::move(context.value())};
    if (made.context.swap_buffers().has_error()) {
        return std::nullopt;
    }
    return made;
}

// One helper for every window without a loop: pump the display until the window has the keyboard,
// or fail at the deadline. Nothing is sent before this returns true.
bool wait_for_focus(glintfx::gltfx_display &display, const glintfx::gltfx_input &input) {
    const auto stop = std::chrono::steady_clock::now() + glintfx::parity::k_deadline;
    while (!input.has_focus()) {
        if (std::chrono::steady_clock::now() >= stop) {
            GLINTFX_CHECK(
                false); // the bare window never took the keyboard: the case cannot send a key
            return false;
        }
        GLINTFX_CHECK(!display.pump_events().has_error());
    }
    return true;
}

} // namespace

// Sabotage (red): the key is delivered to every window, so the older one counts a press too.
GLINTFX_TEST(each_window_gets_only_its_own_input) {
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
        *driver, *display, "GlintFx parity: older",
        [&](auto &older_loop, auto &older_context, const auto &older) {
            GLINTFX_CHECK(in_a_window(
                *driver, *display, "GlintFx parity: newer",
                [&](auto &newer_loop, auto &newer_context, const auto &newer) {
                    std::uint32_t older_presses = 0;
                    GLINTFX_CHECK(step_until(
                        older_loop, older_context, [&] { return !older.has_focus(); },
                        [&] {
                            older_presses +=
                                older.key_presses_this_step(gltfx_physical_key::letter_w);
                        }));
                    driver->key(gltfx_physical_key::letter_w, true);
                    GLINTFX_CHECK(step_until(newer_loop, newer_context, [&] {
                        return newer.key_is_down(gltfx_physical_key::letter_w);
                    }));
                    GLINTFX_CHECK(step_until(
                        older_loop, older_context, [] { return true; },
                        [&] {
                            older_presses +=
                                older.key_presses_this_step(gltfx_physical_key::letter_w);
                        }));
                    GLINTFX_CHECK(older_presses == 0);
                    GLINTFX_CHECK(!older.key_is_down(gltfx_physical_key::letter_w));
                }));
        }));
}

// Sabotage (red): the pump closes every window at each step of any loop, so the newer window's
// press shows during the older window's steps. Five rounds: a tap, twenty steps of the older
// window, each checked to leave the newer window's count as it was, then steps of the newer window
// until it counts.
GLINTFX_TEST(a_window_with_a_loop_closes_only_on_its_own_step) {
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
        *driver, *display, "GlintFx parity: older loop",
        [&](auto &older_loop, auto &older_context, const auto &) {
            GLINTFX_CHECK(in_a_window(
                *driver, *display, "GlintFx parity: newer loop",
                [&](auto &newer_loop, auto &newer_context, const auto &newer) {
                    for (int round = 0; round < 5; ++round) {
                        driver->key(gltfx_physical_key::letter_d, true);
                        driver->key(gltfx_physical_key::letter_d, false);
                        const std::uint32_t before =
                            newer.key_presses_this_step(gltfx_physical_key::letter_d);
                        for (int step = 0; step < 20; ++step) {
                            GLINTFX_CHECK(
                                step_until(older_loop, older_context, [] { return true; }));
                            GLINTFX_CHECK(newer.key_presses_this_step(
                                              gltfx_physical_key::letter_d) == before);
                        }
                        std::uint32_t presses = 0;
                        GLINTFX_CHECK(step_until(newer_loop, newer_context, [&] {
                            presses += newer.key_presses_this_step(gltfx_physical_key::letter_d);
                            return presses > 0;
                        }));
                        GLINTFX_CHECK(presses == 1);
                    }
                }));
        }));
}

// Sabotage (red): a window without a loop does not close on a foreign step, so its count never
// moves.
GLINTFX_TEST(a_window_without_a_loop_closes_once_per_foreign_step) {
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
        *driver, *display, "GlintFx parity: loop window",
        [&](auto &loop, auto &context, const auto &) {
            auto bare = open_bare_window(*display, "GlintFx parity: bare window");
            GLINTFX_CHECK(bare.has_value());
            if (!bare) {
                return;
            }
            driver->newest_window_is("GlintFx parity: bare window");
            const glintfx::gltfx_input &bare_input = bare->window.input();
            if (!wait_for_focus(*display, bare_input)) {
                return;
            }
            driver->key(gltfx_physical_key::letter_d, true);
            driver->key(gltfx_physical_key::letter_d, false);
            // The bare window closes only on a pump: wait, with a deadline, for its count to rise.
            std::uint32_t presses = 0;
            const auto stop = std::chrono::steady_clock::now() + glintfx::parity::k_deadline;
            while (presses == 0 && std::chrono::steady_clock::now() < stop) {
                GLINTFX_CHECK(!display->pump_events().has_error());
                presses += bare_input.key_presses_this_step(gltfx_physical_key::letter_d);
            }
            // Then five steps of the loop window: a foreign step must not count the press a second
            // time.
            std::uint32_t steps_after = 0;
            for (int step = 0; step < 5; ++step) {
                GLINTFX_CHECK(step_until(
                    loop, context, [] { return true; },
                    [&] {
                        steps_after +=
                            bare_input.key_presses_this_step(gltfx_physical_key::letter_d);
                    }));
            }
            GLINTFX_CHECK(presses + steps_after == 1);
        }));
}

// Sabotage (red): a window without a loop closes only at its own pump, never on the pump of the
// display, so the count stays zero through every pump.
GLINTFX_TEST(two_windows_without_loops_close_once_per_pump) {
    const auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    const auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    auto first = open_bare_window(*display, "GlintFx parity: bare one");
    auto second = open_bare_window(*display, "GlintFx parity: bare two");
    GLINTFX_CHECK(first.has_value() && second.has_value());
    if (!first || !second) {
        return;
    }
    driver->newest_window_is("GlintFx parity: bare two");
    if (!wait_for_focus(*display, second->window.input())) {
        return;
    }
    driver->key(gltfx_physical_key::letter_d, true);
    std::uint32_t first_presses = 0;
    std::uint32_t second_presses = 0;
    const auto stop = std::chrono::steady_clock::now() + glintfx::parity::k_deadline;
    while (second_presses == 0 && std::chrono::steady_clock::now() < stop) {
        GLINTFX_CHECK(!display->pump_events().has_error());
        second_presses +=
            second->window.input().key_presses_this_step(gltfx_physical_key::letter_d);
        first_presses += first->window.input().key_presses_this_step(gltfx_physical_key::letter_d);
    }
    GLINTFX_CHECK(second_presses == 1);
    GLINTFX_CHECK(first_presses == 0);
    // Once the press is counted, one more pump must give both windows nothing new.
    GLINTFX_CHECK(!display->pump_events().has_error());
    GLINTFX_CHECK(second->window.input().key_presses_this_step(gltfx_physical_key::letter_d) == 0);
    GLINTFX_CHECK(first->window.input().key_presses_this_step(gltfx_physical_key::letter_d) == 0);
    driver->key(gltfx_physical_key::letter_d, false);
}

// Sabotage (red): moving the window gives it a new input, so the reference taken before the move
// reads nothing down.
GLINTFX_TEST(input_survives_moving_the_window) {
    const auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    const auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    auto before_move = open_bare_window(*display, "GlintFx parity: moved");
    GLINTFX_CHECK(before_move.has_value());
    if (!before_move) {
        return;
    }
    driver->newest_window_is("GlintFx parity: moved");
    if (!wait_for_focus(*display, before_move->window.input())) {
        return;
    }
    const glintfx::gltfx_input &before = before_move->window.input(); // taken before the move
    // The whole bare_window moves, context with window, so the context still dies before the
    // window.
    const bare_window moved = std::move(*before_move);
    driver->key(gltfx_physical_key::letter_d, true);
    const auto stop = std::chrono::steady_clock::now() + glintfx::parity::k_deadline;
    while (!before.key_is_down(gltfx_physical_key::letter_d) &&
           std::chrono::steady_clock::now() < stop) {
        GLINTFX_CHECK(!display->pump_events().has_error());
    }
    GLINTFX_CHECK(before.key_is_down(gltfx_physical_key::letter_d));
    GLINTFX_CHECK(moved.window.input().key_is_down(gltfx_physical_key::letter_d));
    driver->key(gltfx_physical_key::letter_d, false);
}
