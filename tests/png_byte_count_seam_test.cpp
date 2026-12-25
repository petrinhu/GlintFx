// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <limits>

#include "image/png_byte_count.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// png_byte_count_seam_test.cpp - IMG-PNG, the byte count both decode calls share (P-71, C-1,
// DIV-09). SEAM TEST, declared as such: the count that does not fit in std::size_t is reached on a
// 32-bit build only, so the seam is the count function called with a 32-bit limit. It is not an
// end-to-end proof (regra 6 of CLAUDE.md, the isolation rules).

using glintfx::image::detail::png_byte_count;

namespace {

constexpr std::uint64_t k_side_max = 2147483647ULL;      // 2^31 - 1, the widest PNG side
constexpr std::uint64_t k_size_limit_32 = 0xFFFFFFFFULL; // std::size_t of a 32-bit build
constexpr std::uint64_t k_size_limit_64 = std::numeric_limits<std::uint64_t>::max();

} // namespace

// P-71: a 2147483647 by 2147483647 rgba8 image counts 18446744056529682436 bytes, which fits a
// 64-bit std::size_t, and is refused by a 32-bit one (limit_exceeded "pixels" in both calls).
GLINTFX_TEST(byte_count_past_size_t_refused_at_the_seam) {
    const auto wide = png_byte_count(k_side_max, k_side_max, 4, k_size_limit_64);
    GLINTFX_CHECK(wide.has_value());
    GLINTFX_CHECK(wide.value() == 18446744056529682436ULL);
    GLINTFX_CHECK(!png_byte_count(k_side_max, k_side_max, 4, k_size_limit_32).has_value());
    // The smallest count that does not fit the 32-bit limit is refused, one byte past the limit
    // too.
    GLINTFX_CHECK(png_byte_count(k_size_limit_32, 1, 1, k_size_limit_32).has_value());
    GLINTFX_CHECK(!png_byte_count(k_size_limit_32 + 1, 1, 1, k_size_limit_32).has_value());
    // A zero side counts zero, never refused by the size.
    const auto zero = png_byte_count(0, k_side_max, 4, k_size_limit_32);
    GLINTFX_CHECK(zero.has_value());
    GLINTFX_CHECK(zero.value_or(1) == 0);
}
