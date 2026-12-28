// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// image/png_be16.hpp - a big-endian 16-bit value read from the bytes of a chunk (PNG 3
// section 7.1). The caller checks the length first. Internal to the library.

namespace glintfx::image::detail {

inline std::uint16_t png_be16(std::span<const std::byte> bytes, std::size_t at) noexcept {
    const auto high = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[at]));
    const auto low = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(bytes[at + 1]));
    return static_cast<std::uint16_t>((high << 8U) | low);
}

} // namespace glintfx::image::detail
