// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/platform/input/physical_key.hpp>

// platform/input/evdev_key_usage.hpp - atom 2 of INPUT-SEQUENCE-CORE: the Linux key code
// (input-event-codes.h) to the place of the key. unknown for a code the table does not list.

namespace glintfx {

[[nodiscard]] gltfx_physical_key evdev_key_to_physical(std::uint16_t code) noexcept;

} // namespace glintfx
