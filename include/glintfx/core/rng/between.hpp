// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>
#include <cstdint>

#include <glintfx/core/rng/bounds.hpp>
#include <glintfx/core/rng/impl/interval.hpp>
#include <glintfx/core/rng/impl/mode.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/between.hpp - an integer between two values, on both generators. Part of core/rng.hpp.
//
// BOTH ENDS CAN COME OUT by default: gltfx_rng_i32_between(gen, 1, 6) is a die. The fourth
// argument excludes the higher end, the lower one or both (core/rng/bounds.hpp); (1, 7,
// exclude_high) gives the same sequence and the same state as (1, 6).
//
// The draw is one gltfx_rng_u32_below (64 bits: gltfx_rng_u64_below) over the width of the
// interval; the whole range of the type returns the raw word. Equal ends still draw. On
// xoshiro256** an all-zero state is first given the state the seeding rule gives four zero words.
//
// Preconditions, asserted in these inline guards: bounds is one of the four values, and the
// interval is not empty (low > high is a caller error, never a silent swap). With NDEBUG an
// unknown bounds value counts as include_both and an empty interval returns low without drawing;
// neither value is a promise. Proved by: rng_between_test and rng_precondition_test.

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx::detail {
// Internal symbols of ABI, not API: the guards below are the public spelling.
[[nodiscard]] GLINTFX_API std::int32_t rng_i32_between_unguarded(gltfx_pcg32 &gen, std::int32_t low,
                                                                 std::int32_t high,
                                                                 gltfx_rng_bounds bounds) noexcept;
[[nodiscard]] GLINTFX_API std::int32_t rng_i32_between_unguarded(gltfx_xoshiro256ss &gen,
                                                                 std::int32_t low,
                                                                 std::int32_t high,
                                                                 gltfx_rng_bounds bounds) noexcept;
[[nodiscard]] GLINTFX_API std::int64_t rng_i64_between_unguarded(gltfx_pcg32 &gen, std::int64_t low,
                                                                 std::int64_t high,
                                                                 gltfx_rng_bounds bounds) noexcept;
[[nodiscard]] GLINTFX_API std::int64_t rng_i64_between_unguarded(gltfx_xoshiro256ss &gen,
                                                                 std::int64_t low,
                                                                 std::int64_t high,
                                                                 gltfx_rng_bounds bounds) noexcept;
} // namespace glintfx::detail
#else
#include <glintfx/core/rng/impl/between_body.hpp>
#endif

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif

namespace glintfx {
GLINTFX_RNG_NS_BEGIN

[[nodiscard]] inline std::int32_t
gltfx_rng_i32_between(gltfx_pcg32 &gen, std::int32_t low, std::int32_t high,
                      gltfx_rng_bounds bounds = gltfx_rng_bounds::include_both) noexcept {
    assert(detail::is_known_bounds(bounds) &&
           "gltfx_rng_i32_between: bounds must be one of the four gltfx_rng_bounds values");
    assert(!detail::interval_is_empty(low, high, bounds) &&
           "gltfx_rng_i32_between: the interval must not be empty");
    return detail::rng_i32_between_unguarded(gen, low, high, bounds);
}

[[nodiscard]] inline std::int32_t
gltfx_rng_i32_between(gltfx_xoshiro256ss &gen, std::int32_t low, std::int32_t high,
                      gltfx_rng_bounds bounds = gltfx_rng_bounds::include_both) noexcept {
    assert(detail::is_known_bounds(bounds) &&
           "gltfx_rng_i32_between: bounds must be one of the four gltfx_rng_bounds values");
    assert(!detail::interval_is_empty(low, high, bounds) &&
           "gltfx_rng_i32_between: the interval must not be empty");
    return detail::rng_i32_between_unguarded(gen, low, high, bounds);
}

[[nodiscard]] inline std::int64_t
gltfx_rng_i64_between(gltfx_pcg32 &gen, std::int64_t low, std::int64_t high,
                      gltfx_rng_bounds bounds = gltfx_rng_bounds::include_both) noexcept {
    assert(detail::is_known_bounds(bounds) &&
           "gltfx_rng_i64_between: bounds must be one of the four gltfx_rng_bounds values");
    assert(!detail::interval_is_empty(low, high, bounds) &&
           "gltfx_rng_i64_between: the interval must not be empty");
    return detail::rng_i64_between_unguarded(gen, low, high, bounds);
}

[[nodiscard]] inline std::int64_t
gltfx_rng_i64_between(gltfx_xoshiro256ss &gen, std::int64_t low, std::int64_t high,
                      gltfx_rng_bounds bounds = gltfx_rng_bounds::include_both) noexcept {
    assert(detail::is_known_bounds(bounds) &&
           "gltfx_rng_i64_between: bounds must be one of the four gltfx_rng_bounds values");
    assert(!detail::interval_is_empty(low, high, bounds) &&
           "gltfx_rng_i64_between: the interval must not be empty");
    return detail::rng_i64_between_unguarded(gen, low, high, bounds);
}

GLINTFX_RNG_NS_END
} // namespace glintfx
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
