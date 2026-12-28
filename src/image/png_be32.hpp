// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// image/png_be32.hpp - reads a big-endian 32-bit value of a PNG file (PNG 3 section 7.1 "network
// byte order"). The caller has checked that the four bytes exist.

namespace glintfx::image::detail {

inline std::uint32_t png_be32(std::span<const std::byte> bytes, std::size_t at) noexcept {
    return (std::to_integer<std::uint32_t>(bytes[at]) << 24U) |
           (std::to_integer<std::uint32_t>(bytes[at + 1]) << 16U) |
           (std::to_integer<std::uint32_t>(bytes[at + 2]) << 8U) |
           std::to_integer<std::uint32_t>(bytes[at + 3]);
}

} // namespace glintfx::image::detail
