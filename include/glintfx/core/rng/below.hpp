// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>
#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/below.hpp - an integer below a bound, without modulo bias, on both generators. Part of
// core/rng.hpp.
//
// One try of the 32-bit draw takes one PCG32 output, or the high half of one xoshiro256** output.
// One try of the 64-bit draw takes TWO PCG32 outputs, the first one as the high half, or one
// xoshiro256** output. A rejected try is repeated. On xoshiro256** an all-zero state (a
// value-initialized struct) is first given the state the seeding rule gives four zero words, or a
// rejecting bound would never return. Precondition of the four: bound > 0, asserted in these
// inline guards; with NDEBUG a zero bound returns 0. Proved by: rng_test,
// rng_cross_generator_test and rng_precondition_test.

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx::detail {
// Internal symbols of ABI, not API: the guards below are the public spelling.
[[nodiscard]] GLINTFX_API std::uint32_t rng_u32_below_unguarded(gltfx_pcg32 &gen,
                                                                std::uint32_t bound) noexcept;
[[nodiscard]] GLINTFX_API std::uint32_t rng_u32_below_unguarded(gltfx_xoshiro256ss &gen,
                                                                std::uint32_t bound) noexcept;
[[nodiscard]] GLINTFX_API std::uint64_t rng_u64_below_unguarded(gltfx_pcg32 &gen,
                                                                std::uint64_t bound) noexcept;
[[nodiscard]] GLINTFX_API std::uint64_t rng_u64_below_unguarded(gltfx_xoshiro256ss &gen,
                                                                std::uint64_t bound) noexcept;
} // namespace glintfx::detail
#else
#include <glintfx/core/rng/impl/below_body.hpp>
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

// An integer in [0, bound).
[[nodiscard]] inline std::uint32_t gltfx_rng_u32_below(gltfx_pcg32 &gen,
                                                       std::uint32_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u32_below: the bound must be greater than zero");
    return detail::rng_u32_below_unguarded(gen, bound);
}

[[nodiscard]] inline std::uint32_t gltfx_rng_u32_below(gltfx_xoshiro256ss &gen,
                                                       std::uint32_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u32_below: the bound must be greater than zero");
    return detail::rng_u32_below_unguarded(gen, bound);
}

// The 64-bit form of gltfx_rng_u32_below.
[[nodiscard]] inline std::uint64_t gltfx_rng_u64_below(gltfx_pcg32 &gen,
                                                       std::uint64_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u64_below: the bound must be greater than zero");
    return detail::rng_u64_below_unguarded(gen, bound);
}

[[nodiscard]] inline std::uint64_t gltfx_rng_u64_below(gltfx_xoshiro256ss &gen,
                                                       std::uint64_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u64_below: the bound must be greater than zero");
    return detail::rng_u64_below_unguarded(gen, bound);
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
