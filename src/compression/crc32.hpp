// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// compression/crc32.hpp - the CRC-32 of PNG 3 section 5.5 (the reflected polynomial 0xEDB88320, the
// same as gzip, RFC 1952). Internal to the library: not installed, not exported. Decision
// D-WP1-0065: it lives next to the Adler-32 of the inflate, so IMG-INFLATE-PUBLIC can reuse it for
// gzip.
//
// Fed in pieces: start from crc32_initial, feed each piece, then crc32_finish. Feeding in pieces
// gives the same result as feeding at once. The table is built at compile time from the polynomial.

namespace glintfx::compression {

inline constexpr std::uint32_t crc32_initial = 0xFFFFFFFFU;

// Continues a CRC from `state` over `bytes`, returning the new state.
[[nodiscard]] std::uint32_t crc32_feed(std::uint32_t state,
                                       std::span<const std::byte> bytes) noexcept;

// The CRC of the whole sequence fed so far.
[[nodiscard]] constexpr std::uint32_t crc32_finish(std::uint32_t state) noexcept { return ~state; }

// One-shot CRC of `bytes`.
[[nodiscard]] std::uint32_t crc32(std::span<const std::byte> bytes) noexcept;

} // namespace glintfx::compression
