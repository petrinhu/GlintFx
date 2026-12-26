// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include <glintfx/core/rng/impl/mode.hpp>

// Same body gate as every core/rng body (RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/below.hpp>
#include <glintfx/core/rng/impl/weight_sum.hpp>
#include <glintfx/core/rng/unit.hpp>

// core/rng/impl/weighted_index_body.hpp - the bodies of core/rng/weighted_index.hpp. No product
// feeds a sum: the drawn point is only compared, so a fused multiply-add has nothing to contract.

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_FN GLINTFX_API
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_FN inline
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif
// NOLINTBEGIN(misc-definitions-in-headers) reason: one body, two modes (RNG-COMPILED-FN).
namespace glintfx {
namespace detail {
GLINTFX_RNG_NS_BEGIN

template <typename Gen>
[[nodiscard]] std::optional<std::size_t> empty_list_index(Gen &gen) noexcept {
    return rng_u32_below_unguarded(gen, static_cast<std::uint32_t>(gltfx_rng_empty_list_size));
}

// The first index whose running sum passes the point. Precondition: point < the total.
[[nodiscard]] inline std::size_t index_at(std::span<const std::uint32_t> weights,
                                          std::uint64_t point) noexcept {
    std::uint64_t sum = 0u;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        sum += weights[i];
        if (point < sum) {
            return i;
        }
    }
    return weights.size() - 1u;
}

// The same over float weights. If rounding lets the point pass the last sum, the last index of
// positive weight answers.
[[nodiscard]] inline std::size_t index_at(std::span<const float> weights, double point) noexcept {
    double sum = 0.0;
    std::size_t last_positive = 0;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        sum += static_cast<double>(weights[i]);
        if (point < sum) {
            return i;
        }
        last_positive = weights[i] > 0.0F ? i : last_positive;
    }
    return last_positive;
}

template <typename Gen>
[[nodiscard]] std::optional<std::size_t>
integer_weighted_index(Gen &gen, std::span<const std::uint32_t> weights) noexcept {
    if (weights.empty()) {
        return empty_list_index(gen);
    }
    if (!weight_count_can_be_summed(weights.size())) {
        return std::nullopt;
    }
    const std::uint64_t total = weights_total(weights);
    if (total == 0u) {
        return std::nullopt;
    }
    const std::uint64_t point =
        total <= 0xFFFFFFFFu ? rng_u32_below_unguarded(gen, static_cast<std::uint32_t>(total))
                             : rng_u64_below_unguarded(gen, total);
    return index_at(weights, point);
}

template <typename Gen>
[[nodiscard]] std::optional<std::size_t>
float_weighted_index(Gen &gen, std::span<const float> weights) noexcept {
    if (weights.empty()) {
        return empty_list_index(gen);
    }
    const std::optional<double> total = weights_total(weights);
    if (!total.has_value() || !(*total > 0.0)) {
        return std::nullopt;
    }
    return index_at(weights, gltfx_rng_f64_unit(gen) * *total);
}

GLINTFX_RNG_NS_END
} // namespace detail

GLINTFX_RNG_NS_BEGIN

[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_pcg32 &gen, std::span<const std::uint32_t> weights) noexcept {
    return detail::integer_weighted_index(gen, weights);
}

[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_xoshiro256ss &gen, std::span<const std::uint32_t> weights) noexcept {
    return detail::integer_weighted_index(gen, weights);
}

[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_pcg32 &gen, std::span<const float> weights) noexcept {
    return detail::float_weighted_index(gen, weights);
}

[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_xoshiro256ss &gen, std::span<const float> weights) noexcept {
    return detail::float_weighted_index(gen, weights);
}

GLINTFX_RNG_NS_END
} // namespace glintfx
// NOLINTEND(misc-definitions-in-headers) reason: closes the shared-body block above.
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
#endif // body gate (GLINTFX_RNG_LIBRARY_UNIT)
