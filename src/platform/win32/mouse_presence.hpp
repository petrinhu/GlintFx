// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "glintfx/core/vec2.hpp"

namespace glintfx::platform {

// Whether the pointer is inside the window, and where it last was. Every answer says what the
// caller must deliver now; the caller does not decide it again.
class mouse_presence {
  public:
    // True: the pointer just entered, deliver mouse_entered. False when already inside.
    [[nodiscard]] bool enter() noexcept;

    // True: the pointer just left, deliver mouse_left. A button still down keeps it inside (the
    // system can send WM_MOUSELEAVE during a drag); then the answer is false.
    [[nodiscard]] bool leave(bool any_button_down) noexcept;

    // True: the last button came up with the pointer outside the window, deliver mouse_left now.
    // Inside, nothing is delivered and the pointer stays inside.
    [[nodiscard]] bool last_button_released(bool inside_area) noexcept;

    // False when the pointer is at the same position as the last one; true otherwise, the first
    // position included.
    [[nodiscard]] bool moved_to(gltfx_vec2_screen pixel) noexcept;

    [[nodiscard]] bool inside() const noexcept { return m_inside; }

  private:
    bool m_inside = false;
    bool m_has_position = false;
    gltfx_vec2_screen m_last{};
};

} // namespace glintfx::platform
