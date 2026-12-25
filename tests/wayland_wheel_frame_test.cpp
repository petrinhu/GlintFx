// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstdint>
#include <limits>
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

    const auto taken = frame.take();
    GLINTFX_CHECK(taken.has_value() && taken->y == -1.0f);
}

GLINTFX_TEST(discrete_wins_over_continuous) {
    glintfx::platform::wheel_frame frame;
    frame.add_continuous(glintfx::platform::k_wheel_vertical, 50 * glintfx::platform::k_fixed_one);
    frame.add_discrete(glintfx::platform::k_wheel_vertical, 2);

    const auto taken = frame.take();
    GLINTFX_CHECK(taken.has_value() && taken->y == -2.0f);
}

GLINTFX_TEST(ten_continuous_units_are_one_notch) {
    glintfx::platform::wheel_frame frame;
    frame.add_continuous(glintfx::platform::k_wheel_vertical, 10 * glintfx::platform::k_fixed_one);

    const auto taken = frame.take();
    GLINTFX_CHECK(taken.has_value() && taken->y == -1.0f);
}

GLINTFX_TEST(horizontal_axis_keeps_its_sign) {
    glintfx::platform::wheel_frame frame;
    frame.add_discrete(glintfx::platform::k_wheel_horizontal, -2);

    const auto taken = frame.take();
    GLINTFX_CHECK(taken.has_value() && taken->x == -2.0f);
}

GLINTFX_TEST(wheel_away_from_the_user_is_positive) {
    glintfx::platform::wheel_frame frame;
    // Wayland: a negative vertical value is the wheel turned away from the user, so it comes out
    // positive (I17). The positive input case is pinned above: it comes out negative.
    frame.add_high_resolution(glintfx::platform::k_wheel_vertical, -120);

    const auto taken = frame.take();
    GLINTFX_CHECK(taken.has_value() && taken->y == 1.0f);
}

GLINTFX_TEST(a_group_with_no_wheel_gives_nothing_and_take_resets) {
    glintfx::platform::wheel_frame frame;
    GLINTFX_CHECK(!frame.take().has_value());

    frame.add_discrete(glintfx::platform::k_wheel_vertical, 1);
    GLINTFX_CHECK(frame.take().has_value());
    GLINTFX_CHECK(!frame.take().has_value());
}

// A frame may carry more than one message of the same kind for an axis: the protocol says the
// motion vector is the combined motion of all events (wayland.xml, wl_pointer.frame). These
// cases pin the sum, and that the sum does not overflow a 32-bit integer.

GLINTFX_TEST(two_continuous_events_in_one_frame_are_added) {
    glintfx::platform::wheel_frame frame;
    frame.add_continuous(glintfx::platform::k_wheel_vertical, 5 * 256);
    frame.add_continuous(glintfx::platform::k_wheel_vertical, 5 * 256);
    // 2560 units of 1/256: 10 units per notch, so one notch away from the user.
    const auto taken = frame.take();
    GLINTFX_CHECK(taken.has_value() && taken->y == -1.0f);
}

GLINTFX_TEST(two_high_resolution_events_in_one_frame_are_added) {
    glintfx::platform::wheel_frame frame;
    frame.add_high_resolution(glintfx::platform::k_wheel_vertical, 30);
    frame.add_high_resolution(glintfx::platform::k_wheel_vertical, 90);
    const auto taken = frame.take();
    GLINTFX_CHECK(taken.has_value() && taken->y == -1.0f); // 30 + 90 = 120 = one notch
}

GLINTFX_TEST(extreme_wheel_values_do_not_overflow) {
    glintfx::platform::wheel_frame frame;
    const std::int32_t largest = std::numeric_limits<std::int32_t>::max();
    frame.add_high_resolution(glintfx::platform::k_wheel_vertical, largest);
    frame.add_high_resolution(glintfx::platform::k_wheel_vertical, largest);
    const auto notches = frame.take();
    // The exact sum over 120, in double: about 35791394 notches, negative (away from the user).
    // The result is a float, so the bound is relative to its precision (about 6e-8), not absolute.
    const double expected = -(2.0 * static_cast<double>(largest)) / 120.0;
    GLINTFX_CHECK(notches.has_value());
    GLINTFX_CHECK(notches.has_value() && std::fabs(static_cast<double>(notches->y) - expected) <=
                                             std::fabs(expected) * 1e-6);
}
