// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// core/rng/impl/mul_hi64.hpp - the high half of a 64x64 product, which the 64-bit Lemire method
// needs (D-RNG-3). The 128-bit integer type does not exist on every supported compiler, so it is
// computed from four 32-bit partial products, the same code everywhere, with no branch per
// compiler. Part of core/rng.hpp.

namespace glintfx::detail {

// The high 64 bits of the 128-bit product a * b. Total.
[[nodiscard]] inline std::uint64_t mul_hi64(std::uint64_t a, std::uint64_t b) noexcept {
    constexpr std::uint64_t k_low_half = 0xffffffffULL;
    const std::uint64_t a_low = a & k_low_half;
    const std::uint64_t a_high = a >> 32u;
    const std::uint64_t b_low = b & k_low_half;
    const std::uint64_t b_high = b >> 32u;

    // Four partial products of 32 bits each; none of them overflows 64 bits, and the middle
    // column (three terms below 2^32) does not either.
    const std::uint64_t low_low = a_low * b_low;
    const std::uint64_t low_high = a_low * b_high;
    const std::uint64_t high_low = a_high * b_low;
    const std::uint64_t high_high = a_high * b_high;
    const std::uint64_t middle =
        (low_low >> 32u) + (low_high & k_low_half) + (high_low & k_low_half);
    return high_high + (low_high >> 32u) + (high_low >> 32u) + (middle >> 32u);
}

} // namespace glintfx::detail
