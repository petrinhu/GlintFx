// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/drawn_arrow.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

// drawn_arrow.cpp - see drawn_arrow.hpp. The per-pixel rule lives in one function so the
// fill loop only places pixels.

namespace glintfx::platform {

namespace {

constexpr std::uint32_t k_border = 0xFF000000U;
constexpr std::uint32_t k_fill = 0xFFFFFFFFU;
constexpr std::uint32_t k_clear = 0x00000000U;

// Colour of one pixel: x and y run from 0 to k_arrow_side - 1.
constexpr std::uint32_t pixel_color(std::uint32_t x, std::uint32_t y) noexcept {
    constexpr std::uint32_t last = k_arrow_side - 1;
    if (x > y || (x == last && y == last)) {
        return k_clear;
    }
    if (x == 0 || x == y || y == last) {
        return k_border;
    }
    return k_fill;
}

} // namespace

void paint_arrow(std::span<std::uint32_t> argb) noexcept {
    constexpr std::size_t pixels = static_cast<std::size_t>(k_arrow_side) * k_arrow_side;
    if (argb.size() != pixels) {
        return;
    }
    for (std::uint32_t y = 0; y < k_arrow_side; ++y) {
        for (std::uint32_t x = 0; x < k_arrow_side; ++x) {
            argb[static_cast<std::size_t>(y) * k_arrow_side + x] = pixel_color(x, y);
        }
    }
}

} // namespace glintfx::platform
