// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>

#include <glintfx/core/rng/impl/mode.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/bernoulli.hpp - true with a given probability, on both generators. Part of
// core/rng.hpp.
//
// The answer is gltfx_rng_f32_unit(gen) < probability, so 0 is never true, 1 is always true and
// one output is drawn. Precondition: 0 <= probability <= 1, asserted in these inline guards; with
// NDEBUG a NaN or negative probability returns false and one above 1 returns true. Proved by:
// rng_test, rng_cross_generator_test and rng_precondition_test.

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx::detail {
// Internal symbols of ABI, not API: the guards below are the public spelling.
[[nodiscard]] GLINTFX_API bool rng_bernoulli_unguarded(gltfx_pcg32 &gen,
                                                       float probability) noexcept;
[[nodiscard]] GLINTFX_API bool rng_bernoulli_unguarded(gltfx_xoshiro256ss &gen,
                                                       float probability) noexcept;
} // namespace glintfx::detail
#else
#include <glintfx/core/rng/impl/bernoulli_body.hpp>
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

[[nodiscard]] inline bool gltfx_rng_bernoulli(gltfx_pcg32 &gen, float probability) noexcept {
    assert((probability >= 0.0F && probability <= 1.0F) &&
           "gltfx_rng_bernoulli: the probability must be in [0, 1]");
    return detail::rng_bernoulli_unguarded(gen, probability);
}

[[nodiscard]] inline bool gltfx_rng_bernoulli(gltfx_xoshiro256ss &gen, float probability) noexcept {
    assert((probability >= 0.0F && probability <= 1.0F) &&
           "gltfx_rng_bernoulli: the probability must be in [0, 1]");
    return detail::rng_bernoulli_unguarded(gen, probability);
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
