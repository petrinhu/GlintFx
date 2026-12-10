// SPDX-License-Identifier: AGPL-3.0-or-later
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/wheel_frame.hpp"

// wayland_wheel_frame_test.cpp - WL-POINTER atom 7 (ordem-wl-entrada.md section 2.2):
// the three wheel messages of one group become notches. Per axis the most precise wins:
// value120 / 120, then whole steps, then continuous / 10. The vertical axis flips sign
// (I17); the horizontal one does not.

GLINTFX_TEST(thirty_of_120_is_a_quarter) {
    glintfx::platform::wheel_frame frame;
    frame.add_high_resolution(glintfx::platform::k_wheel_vertical, 30);

    const auto notches = frame.take();

    GLINTFX_CHECK(notches.has_value());
    GLINTFX_CHECK(notches->y == -0.25f);
}

GLINTFX_TEST(high_resolution_wins_over_discrete) {
    glintfx::platform::wheel_frame frame;
    frame.add_discrete(glintfx::platform::k_wheel_vertical, 3);
    frame.add_high_resolution(glintfx::platform::k_wheel_vertical, 120);

    GLINTFX_CHECK(frame.take()->y == -1.0f);
}

GLINTFX_TEST(discrete_wins_over_continuous) {
    glintfx::platform::wheel_frame frame;
    frame.add_continuous(glintfx::platform::k_wheel_vertical, 50 * glintfx::platform::k_fixed_one);
    frame.add_discrete(glintfx::platform::k_wheel_vertical, 2);

    GLINTFX_CHECK(frame.take()->y == -2.0f);
}

GLINTFX_TEST(ten_continuous_units_are_one_notch) {
    glintfx::platform::wheel_frame frame;
    frame.add_continuous(glintfx::platform::k_wheel_vertical, 10 * glintfx::platform::k_fixed_one);

    GLINTFX_CHECK(frame.take()->y == -1.0f);
}

GLINTFX_TEST(horizontal_axis_keeps_its_sign) {
    glintfx::platform::wheel_frame frame;
    frame.add_discrete(glintfx::platform::k_wheel_horizontal, -2);

    GLINTFX_CHECK(frame.take()->x == -2.0f);
}

GLINTFX_TEST(a_group_with_no_wheel_gives_nothing_and_take_resets) {
    glintfx::platform::wheel_frame frame;
    GLINTFX_CHECK(!frame.take().has_value());

    frame.add_discrete(glintfx::platform::k_wheel_vertical, 1);
    GLINTFX_CHECK(frame.take().has_value());
    GLINTFX_CHECK(!frame.take().has_value());
}
