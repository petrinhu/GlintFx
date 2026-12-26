// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

// platform/wayland/drawn_arrow.hpp - WL-POINTER atom 12 (ordem-wl-entrada.md section 2.2):
// the arrow we draw ourselves when the system offers no cursor shape. It is a
// k_arrow_side square of ARGB pixels, row by row. The shape is ours: a triangle whose tip
// is the top-left pixel, a border of opaque black, a fill of opaque white, and transparent
// pixels outside it, the cut bottom-right corner included.

namespace glintfx::platform {

inline constexpr std::uint32_t k_arrow_side = 24;

// Fills argb when it holds exactly k_arrow_side * k_arrow_side pixels, and leaves it
// untouched otherwise.
void paint_arrow(std::span<std::uint32_t> argb) noexcept;

} // namespace glintfx::platform
