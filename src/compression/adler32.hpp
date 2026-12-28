// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "compression/deflate_format.hpp"

// adler32.hpp - the Adler-32 checksum of RFC 1950 section 2.2 (the zlib trailer): two sums, A
// starting at 1 and B at 0, each reduced modulo 65521. The byte form serves the inflate, which
// produces one output byte at a time; the span form serves whole buffers and reduces the sums only
// every 5552 bytes.

namespace glintfx::compression::detail {

struct adler32_sums {
    std::uint32_t a = 1;
    std::uint32_t b = 0;
};

inline void adler32_update_byte(adler32_sums &sums, std::uint8_t value) noexcept {
    sums.a = (sums.a + value) % k_adler32_modulus;
    sums.b = (sums.b + sums.a) % k_adler32_modulus;
}

[[nodiscard]] inline std::uint32_t adler32_value(const adler32_sums &sums) noexcept {
    return (sums.b << 16U) | sums.a;
}

// Adds every byte of `bytes` to the sums (adler32.cpp).
void adler32_update(adler32_sums &sums, std::span<const std::byte> bytes) noexcept;

} // namespace glintfx::compression::detail
