// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>

// Same body gate as every core/rng body (RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/below.hpp>
#include <glintfx/core/rng/impl/interval.hpp>
#include <glintfx/core/rng/impl/word_draws_body.hpp>

// core/rng/impl/between_body.hpp - the unguarded bodies of core/rng/between.hpp. An empty
// interval returns low and leaves the state alone. The conversion of the unsigned sum back to the
// signed type is modulo 2^N since C++20, so nothing here is undefined.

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
namespace glintfx::detail {
GLINTFX_RNG_NS_BEGIN

// A width of 0 is the whole range of the type: the raw word is the answer.
template <typename Gen>
[[nodiscard]] std::int32_t i32_between_from(Gen &gen, std::int32_t low, std::int32_t high,
                                            gltfx_rng_bounds bounds) noexcept {
    if (interval_is_empty(low, high, bounds)) {
        return low;
    }
    rng_reject_stuck_state(gen);
    const auto ends = close_interval(low, high, bounds);
    const std::uint32_t width =
        static_cast<std::uint32_t>(ends.high) - static_cast<std::uint32_t>(ends.low) + 1u;
    if (width == 0u) {
        return static_cast<std::int32_t>(rng_word32(gen));
    }
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(ends.low) +
                                     rng_u32_below_unguarded(gen, width));
}

template <typename Gen>
[[nodiscard]] std::int64_t i64_between_from(Gen &gen, std::int64_t low, std::int64_t high,
                                            gltfx_rng_bounds bounds) noexcept {
    if (interval_is_empty(low, high, bounds)) {
        return low;
    }
    rng_reject_stuck_state(gen);
    const auto ends = close_interval(low, high, bounds);
    const std::uint64_t width =
        static_cast<std::uint64_t>(ends.high) - static_cast<std::uint64_t>(ends.low) + 1u;
    if (width == 0u) {
        return static_cast<std::int64_t>(rng_word64(gen));
    }
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(ends.low) +
                                     rng_u64_below_unguarded(gen, width));
}

[[nodiscard]] GLINTFX_RNG_FN std::int32_t
rng_i32_between_unguarded(gltfx_pcg32 &gen, std::int32_t low, std::int32_t high,
                          gltfx_rng_bounds bounds) noexcept {
    return i32_between_from(gen, low, high, bounds);
}

[[nodiscard]] GLINTFX_RNG_FN std::int32_t
rng_i32_between_unguarded(gltfx_xoshiro256ss &gen, std::int32_t low, std::int32_t high,
                          gltfx_rng_bounds bounds) noexcept {
    return i32_between_from(gen, low, high, bounds);
}

[[nodiscard]] GLINTFX_RNG_FN std::int64_t
rng_i64_between_unguarded(gltfx_pcg32 &gen, std::int64_t low, std::int64_t high,
                          gltfx_rng_bounds bounds) noexcept {
    return i64_between_from(gen, low, high, bounds);
}

[[nodiscard]] GLINTFX_RNG_FN std::int64_t
rng_i64_between_unguarded(gltfx_xoshiro256ss &gen, std::int64_t low, std::int64_t high,
                          gltfx_rng_bounds bounds) noexcept {
    return i64_between_from(gen, low, high, bounds);
}

GLINTFX_RNG_NS_END
} // namespace glintfx::detail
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
