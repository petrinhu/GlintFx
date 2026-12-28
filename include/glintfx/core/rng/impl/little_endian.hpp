// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// core/rng/impl/little_endian.hpp - one 64-bit word to and from eight bytes, least significant
// first, whatever the byte order of the machine. Part of core/rng.hpp.

namespace glintfx::detail {

inline void store_le64(std::uint64_t word, std::span<std::uint8_t, 8> bytes) noexcept {
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        bytes[i] = static_cast<std::uint8_t>(word >> (8u * i));
    }
}

[[nodiscard]] inline std::uint64_t load_le64(std::span<const std::uint8_t, 8> bytes) noexcept {
    std::uint64_t word = 0u;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        word |= std::uint64_t{bytes[i]} << (8u * i);
    }
    return word;
}

} // namespace glintfx::detail
