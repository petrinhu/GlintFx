// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/pointer_button_number.hpp"

#include <cstdint>

// platform/input/pointer_button_number.cpp - atom 4 of INPUT-SEQUENCE-CORE. The five named
// buttons take 1 to 5 on every system; the two ranges after them keep their number (N2):
// 0x115 to 0x11F is 6 to 16, and 0x100 to 0x10F is 17 to 32.

namespace glintfx {

namespace {

gltfx_mouse_button named_button(std::uint16_t code) noexcept {
    switch (code) {
    case 0x110:
        return gltfx_mouse_button::left;
    case 0x111:
        return gltfx_mouse_button::right;
    case 0x112:
        return gltfx_mouse_button::middle;
    case 0x113:
        return gltfx_mouse_button::side_1;
    case 0x114:
        return gltfx_mouse_button::side_2;
    default:
        return gltfx_mouse_button::none;
    }
}

gltfx_mouse_button numbered_button(std::uint16_t code) noexcept {
    if (code >= 0x115 && code <= 0x11F) {
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: range checked above
        return static_cast<gltfx_mouse_button>(6 + (code - 0x115));
    }
    if (code >= 0x100 && code <= 0x10F) {
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: range checked above
        return static_cast<gltfx_mouse_button>(17 + (code - 0x100));
    }
    return gltfx_mouse_button::none;
}

} // namespace

gltfx_mouse_button evdev_button_to_mouse(std::uint16_t code) noexcept {
    const gltfx_mouse_button named = named_button(code);
    if (named != gltfx_mouse_button::none) {
        return named;
    }
    return numbered_button(code);
}

} // namespace glintfx
