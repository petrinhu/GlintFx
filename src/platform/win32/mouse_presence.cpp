// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/mouse_presence.hpp"

namespace glintfx::platform {

bool mouse_presence::enter() noexcept {
    if (m_inside) {
        return false;
    }
    m_inside = true;
    return true;
}

bool mouse_presence::leave(bool any_button_down) noexcept {
    if (!m_inside || any_button_down) {
        return false;
    }
    m_inside = false;
    return true;
}

bool mouse_presence::last_button_released(bool inside_area) noexcept {
    if (inside_area) {
        return false;
    }
    const bool was_inside = m_inside;
    m_inside = false;
    return was_inside;
}

bool mouse_presence::moved_to(gltfx_vec2_screen pixel) noexcept {
    if (m_has_position && m_last.x == pixel.x && m_last.y == pixel.y) {
        return false;
    }
    m_has_position = true;
    m_last = pixel;
    return true;
}

} // namespace glintfx::platform
