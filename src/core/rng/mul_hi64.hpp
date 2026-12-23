// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

// core/rng/mul_hi64.hpp - RNG-DIST (D-RNG-3 of the plan), internal: NOT under include/, no
// GLINTFX_API. The 64-bit Lemire method needs the high half of a 64x64 product; the 128-bit
// integer type does not exist on every supported compiler, so it is computed from four 32-bit
// partial products, the same code everywhere, with no branch per compiler.

namespace glintfx {

// The high 64 bits of the 128-bit product a * b. Total.
[[nodiscard]] std::uint64_t mul_hi64(std::uint64_t a, std::uint64_t b) noexcept;

} // namespace glintfx
