// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/pointer_message.hpp"

namespace glintfx::platform {

namespace {

constexpr float k_base_dpi = 96.0F;
constexpr float k_wheel_delta = 120.0F; // WHEEL_DELTA

// The high word of wparam, signed: wheel deltas are signed, XBUTTON ids are not.
short high_word_signed(WPARAM wparam) noexcept {
    return static_cast<short>(
        static_cast<std::uint16_t>((static_cast<std::uint32_t>(wparam) >> 16U) & 0xFFFFU));
}

} // namespace

gltfx_vec2_screen pixel_position_of(POINT client) noexcept {
    return gltfx_vec2_screen{static_cast<float>(client.x), static_cast<float>(client.y)};
}

gltfx_vec2_screen logical_position_of(gltfx_vec2_screen pixel, std::uint32_t dpi) noexcept {
    if (dpi == 0) {
        return pixel;
    }
    const float scale = k_base_dpi / static_cast<float>(dpi);
    return gltfx_vec2_screen{pixel.x * scale, pixel.y * scale};
}

gltfx_mouse_button mouse_button_of(const win32_window_message &message) noexcept {
    switch (message.msg) {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
        return gltfx_mouse_button::left;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        return gltfx_mouse_button::right;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        return gltfx_mouse_button::middle;
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP: {
        const auto which = static_cast<std::uint32_t>(
            (static_cast<std::uint32_t>(message.wparam) >> 16U) & 0xFFFFU);
        if (which == XBUTTON1) {
            return gltfx_mouse_button::side_1;
        }
        if (which == XBUTTON2) {
            return gltfx_mouse_button::side_2;
        }
        return gltfx_mouse_button::none;
    }
    default:
        return gltfx_mouse_button::none;
    }
}

std::uint32_t native_button_code_of(const win32_window_message &message) noexcept {
    switch (message.msg) {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
        return VK_LBUTTON;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        return VK_RBUTTON;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        return VK_MBUTTON;
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP: {
        const auto which = (static_cast<std::uint32_t>(message.wparam) >> 16U) & 0xFFFFU;
        if (which == XBUTTON1) {
            return VK_XBUTTON1;
        }
        if (which == XBUTTON2) {
            return VK_XBUTTON2;
        }
        return 0x100U + which;
    }
    default:
        return 0;
    }
}

gltfx_vec2_screen wheel_notches_of(const win32_window_message &message) noexcept {
    const float notches = static_cast<float>(high_word_signed(message.wparam)) / k_wheel_delta;
    switch (message.msg) {
    case WM_MOUSEWHEEL:
        return gltfx_vec2_screen{0.0F, notches};
    case WM_MOUSEHWHEEL:
        return gltfx_vec2_screen{notches, 0.0F};
    default:
        return gltfx_vec2_screen{0.0F, 0.0F};
    }
}

} // namespace glintfx::platform
