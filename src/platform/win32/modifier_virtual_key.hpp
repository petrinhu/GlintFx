// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "platform/win32/key_state_reader.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// platform/win32/modifier_virtual_key.hpp - WIN-INPUT commit 2, atom 3. Each
// modifier is read from its OWN side (VK_LSHIFT, VK_RSHIFT, ...): the generic
// VK_SHIFT would report a held right Shift as a left one.
namespace glintfx::platform {

// The Win32 virtual-key code of the side of a modifier. 0 for a key that is not
// one of the eight modifiers.
[[nodiscard]] int virtual_key_of(gltfx_physical_key modifier) noexcept;

// The modifier bits (physical_key_modifiers.hpp) of every modifier held now.
[[nodiscard]] std::uint8_t held_modifier_bits(const key_state_reader &keys) noexcept;

} // namespace glintfx::platform
