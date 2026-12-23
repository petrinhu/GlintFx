// SPDX-License-Identifier: AGPL-3.0-or-later
#include "mul_hi64.hpp"

namespace glintfx {

std::uint64_t mul_hi64(std::uint64_t a, std::uint64_t b) noexcept {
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

} // namespace glintfx
