// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/input_slot.hpp - atom 0b of INPUT-SEQUENCE-CORE: the identity of one key or one
// button, known or not. The native code counts only when the key is unknown or the button is none.

namespace glintfx {

struct key_slot {
    gltfx_physical_key key = gltfx_physical_key::unknown;
    std::uint32_t native_code = 0;
};

struct button_slot {
    gltfx_mouse_button button = gltfx_mouse_button::none;
    std::uint32_t native_code = 0;
};

} // namespace glintfx
