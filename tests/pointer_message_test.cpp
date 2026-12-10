// SPDX-License-Identifier: AGPL-3.0-or-later
#if defined(_WIN32)

#include <windows.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/pointer_message.hpp"

namespace {

using glintfx::gltfx_mouse_button;
using glintfx::gltfx_vec2_screen;
using glintfx::platform::logical_position_of;
using glintfx::platform::mouse_button_of;
using glintfx::platform::pixel_position_of;
using glintfx::platform::wheel_notches_of;

glintfx::platform::win32_window_message message(UINT msg, WPARAM wparam) {
    glintfx::platform::win32_window_message out{};
    out.msg = msg;
    out.wparam = wparam;
    return out;
}

} // namespace

GLINTFX_TEST(the_pixel_position_is_the_client_point) {
    const gltfx_vec2_screen pixel = pixel_position_of(POINT{10, 20});
    GLINTFX_CHECK(pixel.x == 10.0F);
    GLINTFX_CHECK(pixel.y == 20.0F);
}

GLINTFX_TEST(at_96_dpi_the_logical_position_is_the_pixel) {
    const gltfx_vec2_screen logical = logical_position_of(gltfx_vec2_screen{200.0F, 100.0F}, 96);
    GLINTFX_CHECK(logical.x == 200.0F);
    GLINTFX_CHECK(logical.y == 100.0F);
}

GLINTFX_TEST(at_192_dpi_the_logical_position_is_half_the_pixel) {
    const gltfx_vec2_screen logical = logical_position_of(gltfx_vec2_screen{200.0F, 100.0F}, 192);
    GLINTFX_CHECK(logical.x == 100.0F);
    GLINTFX_CHECK(logical.y == 50.0F);
}

GLINTFX_TEST(a_zero_dpi_keeps_the_pixel_and_never_divides) {
    const gltfx_vec2_screen logical = logical_position_of(gltfx_vec2_screen{7.0F, 9.0F}, 0);
    GLINTFX_CHECK(logical.x == 7.0F);
    GLINTFX_CHECK(logical.y == 9.0F);
}

GLINTFX_TEST(left_right_and_middle_messages_name_their_button) {
    GLINTFX_CHECK(mouse_button_of(message(WM_LBUTTONDOWN, 0)) == gltfx_mouse_button::left);
    GLINTFX_CHECK(mouse_button_of(message(WM_RBUTTONUP, 0)) == gltfx_mouse_button::right);
    GLINTFX_CHECK(mouse_button_of(message(WM_MBUTTONDOWN, 0)) == gltfx_mouse_button::middle);
}

GLINTFX_TEST(the_high_word_of_xbutton_names_button_4_and_5) {
    GLINTFX_CHECK(mouse_button_of(message(WM_XBUTTONDOWN, MAKEWPARAM(0, XBUTTON1))) ==
                  gltfx_mouse_button::side_1);
    GLINTFX_CHECK(mouse_button_of(message(WM_XBUTTONUP, MAKEWPARAM(0, XBUTTON2))) ==
                  gltfx_mouse_button::side_2);
}

GLINTFX_TEST(a_move_message_names_no_button) {
    GLINTFX_CHECK(mouse_button_of(message(WM_MOUSEMOVE, 0)) == gltfx_mouse_button::none);
}

GLINTFX_TEST(one_vertical_notch_up_is_plus_one_on_y) {
    const gltfx_vec2_screen notches = wheel_notches_of(message(WM_MOUSEWHEEL, MAKEWPARAM(0, 120)));
    GLINTFX_CHECK(notches.x == 0.0F);
    GLINTFX_CHECK(notches.y == 1.0F);
}

GLINTFX_TEST(a_negative_wheel_delta_is_signed) {
    // -240 as the signed high word: two notches down.
    const gltfx_vec2_screen notches =
        wheel_notches_of(message(WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<WORD>(-240))));
    GLINTFX_CHECK(notches.y == -2.0F);
}

GLINTFX_TEST(a_horizontal_wheel_moves_x_only) {
    const gltfx_vec2_screen notches = wheel_notches_of(message(WM_MOUSEHWHEEL, MAKEWPARAM(0, 120)));
    GLINTFX_CHECK(notches.x == 1.0F);
    GLINTFX_CHECK(notches.y == 0.0F);
}

#endif // defined(_WIN32)
