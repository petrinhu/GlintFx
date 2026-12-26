// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <optional>

#include <glintfx/platform/input/physical_key.hpp>

// platform/input/physical_key_modifiers.hpp - atom 1: the modifier bit of a key.

namespace glintfx {

// Left Control to Right Super: bits 0x01 to 0x80, the order of gltfx_input_event's
// held_modifier_keys. Any other key, unknown included, is not a modifier.
[[nodiscard]] constexpr std::optional<std::uint8_t> modifier_bit(gltfx_physical_key key) noexcept {
    switch (key) {
    case gltfx_physical_key::left_control:
        return std::uint8_t{0x01U};
    case gltfx_physical_key::left_shift:
        return std::uint8_t{0x02U};
    case gltfx_physical_key::left_alt:
        return std::uint8_t{0x04U};
    case gltfx_physical_key::left_super:
        return std::uint8_t{0x08U};
    case gltfx_physical_key::right_control:
        return std::uint8_t{0x10U};
    case gltfx_physical_key::right_shift:
        return std::uint8_t{0x20U};
    case gltfx_physical_key::right_alt:
        return std::uint8_t{0x40U};
    case gltfx_physical_key::right_super:
        return std::uint8_t{0x80U};
    default:
        return std::nullopt;
    }
}

} // namespace glintfx
