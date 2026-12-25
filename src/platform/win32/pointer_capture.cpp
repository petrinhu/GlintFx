// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/pointer_capture.hpp"

namespace glintfx::platform {

namespace {

std::uint8_t bit_of(gltfx_mouse_button button) noexcept {
    return static_cast<std::uint8_t>(1U << static_cast<std::uint32_t>(button));
}

} // namespace

capture_request pointer_capture::button_pressed(gltfx_mouse_button button) noexcept {
    if (button == gltfx_mouse_button::none) {
        return capture_request::none;
    }
    const bool was_any_down = any_button_down();
    m_down = static_cast<std::uint8_t>(m_down | bit_of(button));
    return was_any_down ? capture_request::none : capture_request::take;
}

capture_request pointer_capture::button_released(gltfx_mouse_button button) noexcept {
    if (button == gltfx_mouse_button::none || (m_down & bit_of(button)) == 0) {
        return capture_request::none;
    }
    m_down = static_cast<std::uint8_t>(m_down & static_cast<std::uint8_t>(~bit_of(button)));
    return any_button_down() ? capture_request::none : capture_request::give_back;
}

bool pointer_capture::cancel_all() noexcept {
    const bool had_any = any_button_down();
    m_down = 0;
    return had_any;
}

} // namespace glintfx::platform
