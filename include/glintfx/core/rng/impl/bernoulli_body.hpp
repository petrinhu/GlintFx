// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/rng/impl/mode.hpp>

// Same body gate as every core/rng body (RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/unit.hpp>

// core/rng/impl/bernoulli_body.hpp - the unguarded bodies of core/rng/bernoulli.hpp. A NaN or
// negative probability is never above the unit value; one above 1 always is.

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

[[nodiscard]] GLINTFX_RNG_FN bool rng_bernoulli_unguarded(gltfx_pcg32 &gen,
                                                          float probability) noexcept {
    return gltfx_rng_f32_unit(gen) < probability;
}

[[nodiscard]] GLINTFX_RNG_FN bool rng_bernoulli_unguarded(gltfx_xoshiro256ss &gen,
                                                          float probability) noexcept {
    return gltfx_rng_f32_unit(gen) < probability;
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
