// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/pointer_capture.hpp"

using glintfx::gltfx_mouse_button;
using glintfx::platform::capture_request;
using glintfx::platform::pointer_capture;

GLINTFX_TEST(capture_is_taken_on_the_first_button_and_given_back_on_the_last) {
    pointer_capture capture;
    GLINTFX_CHECK(capture.button_pressed(gltfx_mouse_button::left) == capture_request::take);
    GLINTFX_CHECK(capture.button_released(gltfx_mouse_button::left) == capture_request::give_back);
}

GLINTFX_TEST(a_second_button_does_not_take_the_capture_again) {
    pointer_capture capture;
    GLINTFX_CHECK(capture.button_pressed(gltfx_mouse_button::left) == capture_request::take);
    GLINTFX_CHECK(capture.button_pressed(gltfx_mouse_button::right) == capture_request::none);
}

GLINTFX_TEST(releasing_one_of_two_buttons_keeps_the_capture) {
    pointer_capture capture;
    static_cast<void>(capture.button_pressed(gltfx_mouse_button::left));
    static_cast<void>(capture.button_pressed(gltfx_mouse_button::right));
    GLINTFX_CHECK(capture.button_released(gltfx_mouse_button::left) == capture_request::none);
    GLINTFX_CHECK(capture.any_button_down());
    GLINTFX_CHECK(capture.button_released(gltfx_mouse_button::right) == capture_request::give_back);
}

GLINTFX_TEST(a_release_without_a_press_asks_for_nothing) {
    pointer_capture capture;
    GLINTFX_CHECK(capture.button_released(gltfx_mouse_button::middle) == capture_request::none);
    GLINTFX_CHECK(!capture.any_button_down());
}

GLINTFX_TEST(none_is_never_captured) {
    pointer_capture capture;
    GLINTFX_CHECK(capture.button_pressed(gltfx_mouse_button::none) == capture_request::none);
    GLINTFX_CHECK(!capture.any_button_down());
}

GLINTFX_TEST(cancel_all_reports_whether_a_button_was_down) {
    pointer_capture capture;
    GLINTFX_CHECK(!capture.cancel_all());
    static_cast<void>(capture.button_pressed(gltfx_mouse_button::side_1));
    GLINTFX_CHECK(capture.cancel_all());
    GLINTFX_CHECK(!capture.any_button_down());
}
