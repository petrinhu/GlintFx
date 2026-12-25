// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/platform/input/input_event.hpp>

// platform/input/pointer_button_number.hpp - atom 4 of INPUT-SEQUENCE-CORE: the Linux button code
// to the mouse button number. none outside the two ranges (0x100 to 0x10F and 0x110 to 0x11F).

namespace glintfx {

[[nodiscard]] gltfx_mouse_button evdev_button_to_mouse(std::uint16_t code) noexcept;

} // namespace glintfx
