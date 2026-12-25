// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/platform/input/input_event.hpp>

namespace glintfx::platform {

// What the window must do with the mouse capture after a button change.
enum class capture_request : std::uint8_t {
    none,
    take,      // first button down: SetCapture
    give_back, // last button up: the fact goes out first, then ReleaseCapture
};

// Which buttons are down, and when the capture is taken and given back. The capture is held
// while any button is down, so a drag keeps reporting after the pointer leaves the window.
class pointer_capture {
  public:
    [[nodiscard]] capture_request button_pressed(gltfx_mouse_button button) noexcept;
    [[nodiscard]] capture_request button_released(gltfx_mouse_button button) noexcept;

    // Drops every button (focus lost, capture lost). True when a button was down.
    [[nodiscard]] bool cancel_all() noexcept;

    [[nodiscard]] bool any_button_down() const noexcept { return m_down != 0; }

  private:
    // One bit per button: bit N is button N (left 1 up to side_2 5). Bit 0 is never used.
    std::uint8_t m_down = 0;
};

} // namespace glintfx::platform
