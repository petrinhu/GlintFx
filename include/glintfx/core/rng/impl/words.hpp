// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// core/rng/impl/words.hpp - a 64-bit word cut into its high half and joined from two halves, the
// same code in both modes. Part of core/rng.hpp.

namespace glintfx::detail {

[[nodiscard]] inline std::uint32_t high_word(std::uint64_t word) noexcept {
    return static_cast<std::uint32_t>(word >> 32u);
}

// The first argument is the HIGH half. A caller that draws both halves draws them in two
// statements: the order in which C++ evaluates arguments is not specified.
[[nodiscard]] inline std::uint64_t join_words(std::uint32_t high, std::uint32_t low) noexcept {
    return (std::uint64_t{high} << 32u) | std::uint64_t{low};
}

} // namespace glintfx::detail
