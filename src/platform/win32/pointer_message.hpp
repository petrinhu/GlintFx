// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <windows.h>

#include "glintfx/core/vec2.hpp"
#include "platform/win32/window_message.hpp"
#include <glintfx/platform/input/input_event.hpp>

namespace glintfx::platform {

// The pointer position in client pixels, as the window reports it.
[[nodiscard]] gltfx_vec2_screen pixel_position_of(POINT client) noexcept;

// Logical position: pixel * 96 / dpi. A dpi of zero means "no scale known" and keeps the pixel.
[[nodiscard]] gltfx_vec2_screen logical_position_of(gltfx_vec2_screen pixel,
                                                    std::uint32_t dpi) noexcept;

// The button a mouse-button message is about. WM_XBUTTON* carries the side in the high word of
// wparam: XBUTTON1 is side_1 (button 4), XBUTTON2 is side_2 (button 5). Other messages: none.
[[nodiscard]] gltfx_mouse_button mouse_button_of(const win32_window_message &message) noexcept;

// The system's own code for the button, in the key-code space the input step records: the
// virtual-key code of the button (VK_LBUTTON 1, VK_RBUTTON 2, VK_MBUTTON 4, VK_XBUTTON1 5,
// VK_XBUTTON2 6). An undocumented X button id keeps one code for its press and its release:
// 0x100 plus the id. Other messages: zero.
[[nodiscard]] std::uint32_t native_button_code_of(const win32_window_message &message) noexcept;

// Wheel notches on each axis: the signed delta divided by WHEEL_DELTA (120), in fractions.
// WM_MOUSEWHEEL is vertical (y), WM_MOUSEHWHEEL is horizontal (x). Other messages: zero.
[[nodiscard]] gltfx_vec2_screen wheel_notches_of(const win32_window_message &message) noexcept;

} // namespace glintfx::platform
