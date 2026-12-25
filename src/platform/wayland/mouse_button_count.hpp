// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/err.hpp>

// platform/wayland/mouse_button_count.hpp - WL-POINTER atom 13 (ordem-wl-entrada.md section
// 2.2): wl_pointer does not say how many buttons a mouse has. The count is refused as
// `unsupported` rather than guessed; the library works from the button numbers it sees.

namespace glintfx::platform {

[[nodiscard]] gltfx_rslt<std::uint32_t> mouse_button_count() noexcept;

} // namespace glintfx::platform
