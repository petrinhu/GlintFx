// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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

GLINTFX_TEST(negative_positions_keep_their_sign) {
    // A point left of or above the client area is negative; both position functions keep it.
    const gltfx_vec2_screen pixel = pixel_position_of(POINT{-5, -7});
    GLINTFX_CHECK(pixel.x == -5.0F);
    GLINTFX_CHECK(pixel.y == -7.0F);
    const gltfx_vec2_screen logical = logical_position_of(gltfx_vec2_screen{-200.0F, -100.0F}, 192);
    GLINTFX_CHECK(logical.x == -100.0F);
    GLINTFX_CHECK(logical.y == -50.0F);
}

GLINTFX_TEST(at_96_dpi_the_logical_position_is_the_pixel) {
    const gltfx_vec2_screen logical = logical_position_of(gltfx_vec2_screen{200.0F, 100.0F}, 96);
    GLINTFX_CHECK(logical.x == 200.0F);
    GLINTFX_CHECK(logical.y == 100.0F);
}

GLINTFX_TEST(logical_position_follows_the_window_scale) {
    // 144 and 192 dpi: the logical position is pixel * 96 / dpi.
    const gltfx_vec2_screen at_144 = logical_position_of(gltfx_vec2_screen{300.0F, 150.0F}, 144);
    GLINTFX_CHECK(at_144.x == 200.0F);
    GLINTFX_CHECK(at_144.y == 100.0F);
    const gltfx_vec2_screen at_192 = logical_position_of(gltfx_vec2_screen{200.0F, 100.0F}, 192);
    GLINTFX_CHECK(at_192.x == 100.0F);
    GLINTFX_CHECK(at_192.y == 50.0F);
}

GLINTFX_TEST(a_zero_dpi_keeps_the_pixel_and_never_divides) {
    const gltfx_vec2_screen logical = logical_position_of(gltfx_vec2_screen{7.0F, 9.0F}, 0);
    GLINTFX_CHECK(logical.x == 7.0F);
    GLINTFX_CHECK(logical.y == 9.0F);
}

GLINTFX_TEST(left_right_and_middle_messages_name_their_button) {
    // Each of the three buttons: the press and the release name the same button.
    GLINTFX_CHECK(mouse_button_of(message(WM_LBUTTONDOWN, 0)) == gltfx_mouse_button::left);
    GLINTFX_CHECK(mouse_button_of(message(WM_LBUTTONUP, 0)) == gltfx_mouse_button::left);
    GLINTFX_CHECK(mouse_button_of(message(WM_RBUTTONDOWN, 0)) == gltfx_mouse_button::right);
    GLINTFX_CHECK(mouse_button_of(message(WM_RBUTTONUP, 0)) == gltfx_mouse_button::right);
    GLINTFX_CHECK(mouse_button_of(message(WM_MBUTTONDOWN, 0)) == gltfx_mouse_button::middle);
    GLINTFX_CHECK(mouse_button_of(message(WM_MBUTTONUP, 0)) == gltfx_mouse_button::middle);
}

GLINTFX_TEST(side_buttons_are_4_and_5) {
    GLINTFX_CHECK(mouse_button_of(message(WM_XBUTTONDOWN, MAKEWPARAM(0, XBUTTON1))) ==
                  gltfx_mouse_button::side_1);
    GLINTFX_CHECK(mouse_button_of(message(WM_XBUTTONUP, MAKEWPARAM(0, XBUTTON2))) ==
                  gltfx_mouse_button::side_2);
}

GLINTFX_TEST(windows_never_produces_a_button_above_5) {
    // An XBUTTON id other than 1 and 2 names no button.
    GLINTFX_CHECK(mouse_button_of(message(WM_XBUTTONDOWN, MAKEWPARAM(0, 3))) ==
                  gltfx_mouse_button::none);
    GLINTFX_CHECK(mouse_button_of(message(WM_XBUTTONUP, MAKEWPARAM(0, 0))) ==
                  gltfx_mouse_button::none);
}

GLINTFX_TEST(a_move_message_names_no_button) {
    GLINTFX_CHECK(mouse_button_of(message(WM_MOUSEMOVE, 0)) == gltfx_mouse_button::none);
}

GLINTFX_TEST(wheel_away_from_the_user_is_positive) {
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

GLINTFX_TEST(a_quarter_notch_stays_a_quarter) {
    // A delta of 30 is a quarter of a notch (WHEEL_DELTA is 120).
    const gltfx_vec2_screen notches = wheel_notches_of(message(WM_MOUSEWHEEL, MAKEWPARAM(0, 30)));
    GLINTFX_CHECK(notches.y == 0.25F);
}

GLINTFX_TEST(wheel_right_is_positive) {
    const gltfx_vec2_screen notches = wheel_notches_of(message(WM_MOUSEHWHEEL, MAKEWPARAM(0, 120)));
    GLINTFX_CHECK(notches.x == 1.0F);
    GLINTFX_CHECK(notches.y == 0.0F);
}

GLINTFX_TEST(each_button_carries_its_virtual_key_code) {
    GLINTFX_CHECK(glintfx::platform::native_button_code_of(message(WM_LBUTTONDOWN, 0)) ==
                  VK_LBUTTON);
    GLINTFX_CHECK(glintfx::platform::native_button_code_of(message(WM_LBUTTONUP, 0)) == VK_LBUTTON);
    GLINTFX_CHECK(glintfx::platform::native_button_code_of(message(WM_RBUTTONDOWN, 0)) ==
                  VK_RBUTTON);
    GLINTFX_CHECK(glintfx::platform::native_button_code_of(message(WM_MBUTTONUP, 0)) == VK_MBUTTON);
    GLINTFX_CHECK(glintfx::platform::native_button_code_of(
                      message(WM_XBUTTONDOWN, XBUTTON1 << 16U)) == VK_XBUTTON1);
    GLINTFX_CHECK(glintfx::platform::native_button_code_of(
                      message(WM_XBUTTONUP, XBUTTON2 << 16U)) == VK_XBUTTON2);
    GLINTFX_CHECK(glintfx::platform::native_button_code_of(message(WM_MOUSEMOVE, 0)) == 0U);
}

GLINTFX_TEST(an_undocumented_side_button_keeps_one_code_for_press_and_release) {
    // XBUTTON id 3 is not documented: the code is 0x100 plus the id, the same on press and release.
    const auto down = glintfx::platform::native_button_code_of(message(WM_XBUTTONDOWN, 3U << 16U));
    const auto up = glintfx::platform::native_button_code_of(message(WM_XBUTTONUP, 3U << 16U));
    GLINTFX_CHECK(down == 0x103U);
    GLINTFX_CHECK(down == up);
    GLINTFX_CHECK(mouse_button_of(message(WM_XBUTTONDOWN, 3U << 16U)) == gltfx_mouse_button::none);
}

#endif // defined(_WIN32)
