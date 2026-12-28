// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>

// Compiled mode defines these functions only in the library's own unit, which sets
// GLINTFX_RNG_LIBRARY_UNIT (set by the library's rng sources). Any other unit that includes
// this body (the header hygiene test) gets nothing, so it cannot shadow the library's
// definitions (ODR, RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)

// core/rng/impl/splitmix64_body.hpp - the body of the SplitMix64 functions. Included by
// splitmix64.hpp in header-only mode and by the library's splitmix64 unit in compiled mode.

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
// Header-only here; compiled once in the library's splitmix64 unit.
namespace glintfx {
GLINTFX_RNG_NS_BEGIN

// Advances the SplitMix64 counter one step and returns 64 bits of output. Total
// and allocation-free.
[[nodiscard]] GLINTFX_RNG_FN std::uint64_t gltfx_splitmix64_next(gltfx_splitmix64 &gen) noexcept {
    gen.state += detail::k_splitmix_gamma;
    return detail::splitmix_mix(gen.state);
}

// Derives the seed of child `id` from `parent`: SplitMix64 output number id+1
// from a counter that starts at parent. For one parent, distinct ids give
// distinct seeds (the increment is odd), so siblings never share a seed. Pure
// and stateless. The eight children of the SplitMix64 reference seed
// 1477776061723855037 are that seed's own published SplitMix64 outputs
// (rng_test).
[[nodiscard]] GLINTFX_RNG_FN std::uint64_t gltfx_seed_derive(std::uint64_t parent,
                                                             std::uint64_t id) noexcept {
    // The +1 keeps child 0 off the parent's own counter position (D-OS-2).
    return detail::splitmix_mix(parent + (id + 1u) * detail::k_splitmix_gamma);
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
