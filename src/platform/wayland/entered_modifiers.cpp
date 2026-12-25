// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/entered_modifiers.hpp"

#include <cstdint>
#include <span>

#include "platform/input/evdev_key_usage.hpp"
#include "platform/input/physical_key_modifiers.hpp"

// entered_modifiers.cpp - see entered_modifiers.hpp. A code above 0xFFFF cannot be an evdev
// key, so it is skipped rather than truncated into one that is.

namespace glintfx::platform {

std::uint8_t entered_modifier_bits(std::span<const std::uint32_t> evdev_keys) noexcept {
    std::uint8_t bits = 0;
    for (const std::uint32_t code : evdev_keys) {
        if (code > 0xFFFFU) {
            continue;
        }
        const auto bit =
            glintfx::modifier_bit(glintfx::evdev_key_to_physical(static_cast<std::uint16_t>(code)));
        if (bit.has_value()) {
            bits = static_cast<std::uint8_t>(bits | *bit);
        }
    }
    return bits;
}

} // namespace glintfx::platform
