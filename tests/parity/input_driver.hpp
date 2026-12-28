// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_driver.hpp - what the common input cases ask of the system. It promises only
// what both systems do: the newest window has the keyboard and is on top. Linux drives it through
// the compositor of the test container (input_driver_wayland.cpp); Windows through SendInput
// (input_driver_win32.cpp).
#pragma once

#include <memory>
#include <string_view>

#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

namespace glintfx::parity {

class input_driver {
  public:
    input_driver() = default;
    input_driver(const input_driver &) = delete;
    input_driver &operator=(const input_driver &) = delete;
    virtual ~input_driver() = default;

    // Names the newest window; the driver finds it by its title.
    virtual void newest_window_is(std::string_view title) = 0;
    virtual void key(gltfx_physical_key key, bool down) = 0;
    // Presses and releases the key as one pair, sent together: both events reach the system before
    // the window reads anything. A case of a short tap needs this, and key() twice does not give
    // it.
    virtual void tap(gltfx_physical_key key) = 0;
    // Moves the pointer to the centre of the newest window.
    virtual void move_to_newest_center() = 0;
    // Moves the pointer by a step from where the driver last put it.
    virtual void move_by(int x, int y) = 0;
    virtual void button(gltfx_mouse_button button, bool down) = 0;
    // Lets go of every key and button this driver still holds.
    virtual void release_all() = 0;
};

// The driver of this system, or nullptr when the system cannot drive input here (the guard
// refused): the case then fails. Defined in the platform file.
std::unique_ptr<input_driver> make_platform_driver();

} // namespace glintfx::parity
