// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/adler32.hpp"

#include <algorithm>

// adler32.cpp - the whole-buffer form. 5552 is the longest run of bytes for which the unreduced
// sums cannot overflow 32 bits (the bound zlib uses), so the reduction happens once per run, not
// per byte.

namespace glintfx::compression::detail {

void adler32_update(adler32_sums &sums, std::span<const std::byte> bytes) noexcept {
    constexpr std::size_t run = 5552;
    std::size_t index = 0;
    while (index < bytes.size()) {
        const std::size_t count = std::min(run, bytes.size() - index);
        for (std::size_t offset = 0; offset < count; ++offset) {
            sums.a += std::to_integer<std::uint32_t>(bytes[index + offset]);
            sums.b += sums.a;
        }
        sums.a %= k_adler32_modulus;
        sums.b %= k_adler32_modulus;
        index += count;
    }
}

} // namespace glintfx::compression::detail
