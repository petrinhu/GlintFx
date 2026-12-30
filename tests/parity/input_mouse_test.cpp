// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_mouse_test.cpp - the mouse promises both systems keep: a move by a number of
// pixels moves the reported pointer by that many pixels (the window is at scale 1, checked first),
// and a drag that leaves the window keeps the pointer INSIDE the window until the button is
// released (I9).

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "input_common.hpp"

namespace {

using glintfx::gltfx_mouse_button;
using glintfx::parity::driver_for_case;
using glintfx::parity::driver_release;
using glintfx::parity::in_a_window;
using glintfx::parity::step_until;

} // namespace

// Sabotage (red): move_by moves twice as far as it was asked, so the reported move is 40, not 20.
GLINTFX_TEST(a_move_by_is_the_same_move_in_the_window) {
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
        *driver, *display, "GlintFx parity: move",
        [&](auto &loop, auto &context, const auto &input) {
            driver->move_to_newest_center();
            // The centre of the case window (640 by 480 logical, scale 1) is
            // (320, 240). "Inside" alone can come from an earlier move, so
            // the pointer has to be at THAT centre before `before` is read.
            GLINTFX_CHECK(step_until(loop, context, [&] {
                const auto pixel = input.mouse_pixel_position();
                return input.mouse_is_inside_window() && pixel.x == 320.0F && pixel.y == 240.0F;
            }));
            // scale 1: the pixel and the logical position of one point are
            // the same number
            GLINTFX_CHECK(input.mouse_pixel_position().x == input.mouse_logical_position().x);
            const double before = input.mouse_pixel_position().x;
            driver->move_by(20, 0);
            const bool moved = step_until(
                loop, context, [&] { return input.mouse_pixel_position().x - before == 20.0; });
            if (!moved) {
                (void)std::fprintf(stderr,
                                   "a_move_by_is_the_same_move_in_the_window: antes "
                                   "%.2f, depois %.2f, pediu 20\n",
                                   before, input.mouse_pixel_position().x);
            }
            GLINTFX_CHECK(moved);
        }));
}

// Sabotage (red): the window reports the pointer as left as soon as it is outside, not on the
// release.
GLINTFX_TEST(a_drag_out_of_the_window_keeps_the_mouse_inside_until_released) {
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
        *driver, *display, "GlintFx parity: drag",
        [&](auto &loop, auto &context, const auto &input) {
            driver->move_to_newest_center();
            GLINTFX_CHECK(
                step_until(loop, context, [&] { return input.mouse_is_inside_window(); }));
            driver->button(gltfx_mouse_button::left, true);
            GLINTFX_CHECK(step_until(loop, context, [&] {
                return input.mouse_button_is_down(gltfx_mouse_button::left);
            }));
            // Past the right edge of the 640 pixel window. The wait asks only for x past the
            // window's width: the system may clip the move at the screen edge, so the distance
            // asked is not checked.
            driver->move_by(400, 0);
            GLINTFX_CHECK(
                step_until(loop, context, [&] { return input.mouse_pixel_position().x > 640.0; }));
            GLINTFX_CHECK(input.mouse_is_inside_window());
            GLINTFX_CHECK(input.mouse_button_is_down(gltfx_mouse_button::left));
            driver->button(gltfx_mouse_button::left, false);
            GLINTFX_CHECK(
                step_until(loop, context, [&] { return !input.mouse_is_inside_window(); }));
        }));
}
