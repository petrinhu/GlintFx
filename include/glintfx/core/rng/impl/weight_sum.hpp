// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

// core/rng/impl/weight_sum.hpp - the sum of the weights of gltfx_rng_weighted_index, the same
// code in both modes. Part of core/rng.hpp.

namespace glintfx::detail {

// Up to 2^32 integer weights of 32 bits add up without passing 2^64 - 1.
[[nodiscard]] inline bool weight_count_can_be_summed(std::uint64_t count) noexcept {
    return count <= (std::uint64_t{1} << 32u);
}

// Precondition: weight_count_can_be_summed(weights.size()).
[[nodiscard]] inline std::uint64_t weights_total(std::span<const std::uint32_t> weights) noexcept {
    std::uint64_t total = 0u;
    for (const std::uint32_t weight : weights) {
        total += weight;
    }
    return total;
}

// No value when a weight is NaN, negative or infinite. The sum is in index order.
[[nodiscard]] inline std::optional<double> weights_total(std::span<const float> weights) noexcept {
    double total = 0.0;
    for (const float weight : weights) {
        // Written so that a NaN fails the test. The parentheses stop the max macro of <windows.h>.
        if (!(weight >= 0.0F && weight <= (std::numeric_limits<float>::max)())) {
            return std::nullopt;
        }
        total += static_cast<double>(weight);
    }
    return total;
}

} // namespace glintfx::detail
