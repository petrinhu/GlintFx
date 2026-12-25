// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

// platform/wayland/entered_modifiers.hpp - WL-KEYBOARD atom 3 (ordem-wl-entrada.md
// section 2.1): the modifiers already held when a surface is entered. wl_keyboard.enter
// carries the keys down at that moment; this gives their bits in held_modifier_keys
// order (physical_key_modifiers.hpp). Keys that are not modifiers add nothing, and
// codes the core does not list (unknown included) add nothing either.

namespace glintfx::platform {

// evdev_keys are Linux input-event-codes values, as wl_keyboard sends them.
[[nodiscard]] std::uint8_t
entered_modifier_bits(std::span<const std::uint32_t> evdev_keys) noexcept;

} // namespace glintfx::platform
