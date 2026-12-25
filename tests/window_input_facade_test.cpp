// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
//
// window_input_facade_test.cpp - gltfx_window::input() on a real display. It needs a display
// server, so it runs in the container of the Linux suite (KWin with the test injector), and on the
// CI for Windows. Nothing here injects input: the cases read what is true of a window that has not
// yet taken a step.

#include <utility>

#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// A window that has not closed a step: nothing is down, nothing is counted, no event, no focus.
// The reference is the one gltfx_window::input() returns.
GLINTFX_TEST(input_is_empty_before_the_first_step) {
    auto display = glintfx::gltfx_display::open();
    GLINTFX_CHECK(display.has_value());
    auto window = glintfx::gltfx_window::open(
        display.value(),
        glintfx::gltfx_window_desc{.title = "", .application_id = "", .logical_size = {320, 240}});
    GLINTFX_CHECK(window.has_value());

    const glintfx::gltfx_input &input = window.value().input();
    GLINTFX_CHECK(!input.has_focus());
    GLINTFX_CHECK(!input.key_is_down(glintfx::gltfx_physical_key::space_key));
    GLINTFX_CHECK(input.key_presses_this_step(glintfx::gltfx_physical_key::space_key) == 0);
    GLINTFX_CHECK(input.events().empty());
}

// The reference taken before the window moves still reads the same window after the move.
GLINTFX_TEST(input_survives_moving_the_window) {
    auto display = glintfx::gltfx_display::open();
    GLINTFX_CHECK(display.has_value());
    auto window = glintfx::gltfx_window::open(
        display.value(),
        glintfx::gltfx_window_desc{.title = "", .application_id = "", .logical_size = {320, 240}});
    GLINTFX_CHECK(window.has_value());

    const glintfx::gltfx_input &before = window.value().input();
    const glintfx::gltfx_window moved = std::move(window.value());
    const glintfx::gltfx_input &after = moved.input();
    GLINTFX_CHECK(&before == &after);
    GLINTFX_CHECK(after.events().empty());
}
