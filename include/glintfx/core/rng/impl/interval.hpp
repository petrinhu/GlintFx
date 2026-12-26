// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <type_traits>

#include <glintfx/core/rng/bounds.hpp>

// core/rng/impl/interval.hpp - the interval between two values and the ends chosen for it, the
// same code in both modes. Part of core/rng.hpp.

namespace glintfx::detail {

template <typename Int> struct closed_interval {
    Int low;
    Int high;
};

[[nodiscard]] inline bool is_known_bounds(gltfx_rng_bounds bounds) noexcept {
    return bounds <= gltfx_rng_bounds::exclude_both;
}

// A value outside the enumeration counts as include_both.
[[nodiscard]] inline gltfx_rng_bounds known_bounds(gltfx_rng_bounds bounds) noexcept {
    return is_known_bounds(bounds) ? bounds : gltfx_rng_bounds::include_both;
}

// True when no value is left between the two ends. No subtraction can overflow: the width of two
// ordered values is exact in the unsigned type.
template <typename Int>
[[nodiscard]] bool interval_is_empty(Int low, Int high, gltfx_rng_bounds bounds) noexcept {
    using Unsigned = std::make_unsigned_t<Int>;
    if (known_bounds(bounds) == gltfx_rng_bounds::include_both) {
        return low > high;
    }
    if (low >= high) {
        return true;
    }
    return bounds == gltfx_rng_bounds::exclude_both &&
           static_cast<Unsigned>(high) - static_cast<Unsigned>(low) < Unsigned{2};
}

// The same interval with both ends included. Precondition: !interval_is_empty(low, high, bounds).
template <typename Int>
[[nodiscard]] closed_interval<Int> close_interval(Int low, Int high,
                                                  gltfx_rng_bounds bounds) noexcept {
    const gltfx_rng_bounds known = known_bounds(bounds);
    const bool skip_low =
        known == gltfx_rng_bounds::exclude_low || known == gltfx_rng_bounds::exclude_both;
    const bool skip_high =
        known == gltfx_rng_bounds::exclude_high || known == gltfx_rng_bounds::exclude_both;
    return {static_cast<Int>(low + (skip_low ? 1 : 0)),
            static_cast<Int>(high - (skip_high ? 1 : 0))};
}

} // namespace glintfx::detail
