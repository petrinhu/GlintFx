// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/modifier_virtual_key.hpp"

#include "platform/input/physical_key_modifiers.hpp"

namespace glintfx::platform {

namespace {

// Win32 VK_* codes, written as numbers so this file needs no <windows.h>.
constexpr int k_vk_lshift = 0xA0;
constexpr int k_vk_rshift = 0xA1;
constexpr int k_vk_lcontrol = 0xA2;
constexpr int k_vk_rcontrol = 0xA3;
constexpr int k_vk_lmenu = 0xA4; // left Alt
constexpr int k_vk_rmenu = 0xA5; // right Alt (AltGr on many layouts)
constexpr int k_vk_lwin = 0x5B;
constexpr int k_vk_rwin = 0x5C;

constexpr std::uint8_t k_no_modifiers = 0;

} // namespace

int virtual_key_of(gltfx_physical_key modifier) noexcept {
    switch (modifier) {
    case gltfx_physical_key::left_shift:
        return k_vk_lshift;
    case gltfx_physical_key::right_shift:
        return k_vk_rshift;
    case gltfx_physical_key::left_control:
        return k_vk_lcontrol;
    case gltfx_physical_key::right_control:
        return k_vk_rcontrol;
    case gltfx_physical_key::left_alt:
        return k_vk_lmenu;
    case gltfx_physical_key::right_alt:
        return k_vk_rmenu;
    case gltfx_physical_key::left_super:
        return k_vk_lwin;
    case gltfx_physical_key::right_super:
        return k_vk_rwin;
    default:
        return 0;
    }
}

std::uint8_t held_modifier_bits(const key_state_reader &keys) noexcept {
    std::uint8_t bits = k_no_modifiers;
    constexpr gltfx_physical_key k_modifiers[] = {
        gltfx_physical_key::left_control,  gltfx_physical_key::left_shift,
        gltfx_physical_key::left_alt,      gltfx_physical_key::left_super,
        gltfx_physical_key::right_control, gltfx_physical_key::right_shift,
        gltfx_physical_key::right_alt,     gltfx_physical_key::right_super,
    };
    for (const gltfx_physical_key modifier : k_modifiers) {
        if (keys.is_down(virtual_key_of(modifier))) {
            if (const auto bit = modifier_bit(modifier)) {
                bits = static_cast<std::uint8_t>(bits | *bit);
            }
        }
    }
    return bits;
}

} // namespace glintfx::platform
