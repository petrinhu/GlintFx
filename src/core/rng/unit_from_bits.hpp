// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

// core/rng/unit_from_bits.hpp - RNG-DIST (D-RNG-5 of the plan), internal: NOT under include/,
// no GLINTFX_API. Turns the HIGH bits of a generator output into a value in [0, 1): the integer
// fits the significand exactly and the multiplication by a power of two is exact, so 1 is never
// produced.

namespace glintfx {

// 24 high bits of a 32-bit output.
[[nodiscard]] float unit_f32_from_bits(std::uint32_t bits) noexcept;

// 53 high bits of a 64-bit output.
[[nodiscard]] double unit_f64_from_bits(std::uint64_t bits) noexcept;

} // namespace glintfx
