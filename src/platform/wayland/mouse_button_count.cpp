// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/mouse_button_count.hpp"

#include <cstdint>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

// mouse_button_count.cpp - see mouse_button_count.hpp.

namespace glintfx::platform {

gltfx_rslt<std::uint32_t> mouse_button_count() noexcept {
    return gltfx_rslt<std::uint32_t>::err(gltfx_err(gltfx_err_code::unsupported));
}

} // namespace glintfx::platform
