// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/mouse_presence.hpp"

using glintfx::gltfx_vec2_screen;
using glintfx::platform::mouse_presence;

GLINTFX_TEST(a_move_to_the_same_position_is_dropped) {
    mouse_presence presence;
    GLINTFX_CHECK(presence.moved_to(gltfx_vec2_screen{10.0F, 20.0F}));
    GLINTFX_CHECK(!presence.moved_to(gltfx_vec2_screen{10.0F, 20.0F}));
    GLINTFX_CHECK(presence.moved_to(gltfx_vec2_screen{11.0F, 20.0F}));
}

GLINTFX_TEST(a_press_before_any_move_enters_first) {
    // A press with no move before it: the entry is delivered first, then the first position.
    mouse_presence presence;
    GLINTFX_CHECK(presence.enter());
    GLINTFX_CHECK(presence.inside());
    GLINTFX_CHECK(presence.moved_to(gltfx_vec2_screen{5.0F, 5.0F}));
}

GLINTFX_TEST(a_wheel_from_outside_does_not_enter_the_window) {
    // The wheel never calls enter(): the pointer stays outside, and nothing is left to deliver.
    mouse_presence presence;
    GLINTFX_CHECK(!presence.inside());
    GLINTFX_CHECK(!presence.leave(false));
    GLINTFX_CHECK(!presence.inside());
}

GLINTFX_TEST(entering_twice_reports_the_entry_once) {
    mouse_presence presence;
    GLINTFX_CHECK(presence.enter());
    GLINTFX_CHECK(!presence.enter());
}

GLINTFX_TEST(mouse_left_waits_for_the_last_release) {
    // A leave with a button still down is no leave; the last release outside delivers it.
    mouse_presence presence;
    static_cast<void>(presence.enter());
    GLINTFX_CHECK(!presence.leave(true));
    GLINTFX_CHECK(presence.inside());
    GLINTFX_CHECK(presence.last_button_released(false));
    GLINTFX_CHECK(!presence.inside());
}

GLINTFX_TEST(a_last_release_inside_sends_no_left) {
    mouse_presence presence;
    static_cast<void>(presence.enter());
    GLINTFX_CHECK(!presence.last_button_released(true));
    GLINTFX_CHECK(presence.inside());
}
