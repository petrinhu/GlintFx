// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>
#include <cstdint>

#include <glintfx/core/rng/mode.hpp>
#include <glintfx/core/rng/mul_hi64.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/unit_from_bits.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/distributions.hpp - the distributions of core/rng.hpp. The bounded draws are written
// from D. Lemire, "Fast Random Integer Generation in an Interval"
// (https://arxiv.org/abs/1805.10941); nothing is copied (GL-29). A zero bound falls through both
// methods: the low half of the product is never below zero, so no remainder is taken and the
// result is 0.
//
// The preconditions (zero bound; probability outside [0, 1] or NaN) are asserted here, in the
// inline guards, in both modes (RNG-DIST, P6). The guards call the unguarded bodies, which are
// compiled into the library in compiled mode and inline in header-only mode (core/rng/impl/).

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx {
[[nodiscard]] GLINTFX_API float gltfx_rng_f32_unit(gltfx_pcg32 &gen) noexcept;
[[nodiscard]] GLINTFX_API double gltfx_rng_f64_unit(gltfx_xoshiro256ss &gen) noexcept;

namespace detail {
// Internal symbols of ABI, not API: the guards above are the public spelling.
[[nodiscard]] GLINTFX_API std::uint32_t rng_u32_below_unguarded(gltfx_pcg32 &gen,
                                                                std::uint32_t bound) noexcept;
[[nodiscard]] GLINTFX_API std::uint64_t rng_u64_below_unguarded(gltfx_xoshiro256ss &gen,
                                                                std::uint64_t bound) noexcept;
[[nodiscard]] GLINTFX_API bool rng_bernoulli_unguarded(gltfx_pcg32 &gen,
                                                       float probability) noexcept;
} // namespace detail
} // namespace glintfx
#else
#include <glintfx/core/rng/impl/distributions_body.hpp>
#endif
#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_FN GLINTFX_API
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_FN inline
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif

namespace glintfx {
GLINTFX_RNG_NS_BEGIN

// An integer in [0, bound) without modulo bias. Precondition: bound > 0.
[[nodiscard]] inline std::uint32_t gltfx_rng_u32_below(gltfx_pcg32 &gen,
                                                       std::uint32_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u32_below: the bound must be greater than zero");
    return detail::rng_u32_below_unguarded(gen, bound);
}

// The 64-bit form of gltfx_rng_u32_below. Precondition: bound > 0. A generator
// in the all-zero state (a value-initialized struct) is first given the state
// the seeding rule gives four zero words, or a rejecting bound would never
// return. Proved by: rng_test.
[[nodiscard]] inline std::uint64_t gltfx_rng_u64_below(gltfx_xoshiro256ss &gen,
                                                       std::uint64_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u64_below: the bound must be greater than zero");
    return detail::rng_u64_below_unguarded(gen, bound);
}

// True with the given probability: a unit float drawn from gen is below it, so 0
// is never true and 1 is always true. Draws one output. Precondition:
// 0 <= probability <= 1.
[[nodiscard]] inline bool gltfx_rng_bernoulli(gltfx_pcg32 &gen, float probability) noexcept {
    assert((probability >= 0.0F && probability <= 1.0F) &&
           "gltfx_rng_bernoulli: the probability must be in [0, 1]");
    return detail::rng_bernoulli_unguarded(gen, probability);
}

GLINTFX_RNG_NS_END
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
} // namespace glintfx
