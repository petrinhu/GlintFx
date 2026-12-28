// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// core/rng/impl/unit_from_bits.hpp - turns the HIGH bits of a generator output into a value in
// [0, 1) (D-RNG-5): the integer fits the significand exactly and the multiplication by a power of
// two is exact, so 1 is never produced. Part of core/rng.hpp.

namespace glintfx::detail {

// 24 high bits of a 32-bit output.
[[nodiscard]] inline float unit_f32_from_bits(std::uint32_t bits) noexcept {
    return static_cast<float>(bits >> 8u) * 0x1.0p-24F;
}

// 53 high bits of a 64-bit output.
[[nodiscard]] inline double unit_f64_from_bits(std::uint64_t bits) noexcept {
    return static_cast<double>(bits >> 11u) * 0x1.0p-53;
}

} // namespace glintfx::detail
