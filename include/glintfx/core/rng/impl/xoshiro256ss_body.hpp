// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>

// Compiled mode defines these functions only in the library's own unit, which sets
// GLINTFX_RNG_LIBRARY_UNIT (set by the library's rng sources). Any other unit that includes
// this body (the header hygiene test) gets nothing, so it cannot shadow the library's
// definitions (ODR, RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/splitmix64.hpp>

// core/rng/impl/xoshiro256ss_body.hpp - the body of the xoshiro256** functions. Included by
// xoshiro256ss.hpp in header-only mode and by the library's xoshiro256ss unit in compiled mode.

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
// Header-only here; compiled once in the library's xoshiro256ss unit.
namespace glintfx {
GLINTFX_RNG_NS_BEGIN

// Seeds a xoshiro256** state from one 64-bit seed: the words are four
// SplitMix64 outputs from the seed, in order w0..w3, as the authors recommend
// for a 64-bit seed.
[[nodiscard]] GLINTFX_RNG_FN gltfx_xoshiro256ss
gltfx_xoshiro256ss_seeded(std::uint64_t seed) noexcept {
    gltfx_splitmix64 sm{seed};
    const std::uint64_t w0 = gltfx_splitmix64_next(sm);
    const std::uint64_t w1 = gltfx_splitmix64_next(sm);
    const std::uint64_t w2 = gltfx_splitmix64_next(sm);
    const std::uint64_t w3 = gltfx_splitmix64_next(sm);
    return detail::xoshiro_state_from_words(w0, w1, w2, w3);
}

// Advances the generator one step and returns 64 bits of output. Total and
// allocation-free.
[[nodiscard]] GLINTFX_RNG_FN std::uint64_t
gltfx_xoshiro256ss_next(gltfx_xoshiro256ss &gen) noexcept {
    const std::uint64_t result = detail::rotl64(gen.words[1] * 5u, 7u) * 9u;
    detail::xoshiro_advance(gen);
    return result;
}

// Advances the generator by 2^128 steps in one call, so one generator yields
// 2^128 subsequences that never overlap in practice. Two generators from the
// same state that both jump stay equal.
GLINTFX_RNG_FN void gltfx_xoshiro256ss_jump(gltfx_xoshiro256ss &gen) noexcept {
    // Accumulate the state reached at every set bit of the polynomial, then adopt
    // the accumulation.
    std::array<std::uint64_t, 4> acc = {0u, 0u, 0u, 0u};
    for (const std::uint64_t word : detail::k_jump_polynomial) {
        for (unsigned bit = 0; bit < 64u; ++bit) {
            if (((word >> bit) & 1u) != 0u) {
                for (std::size_t i = 0; i < acc.size(); ++i) {
                    acc[i] ^= gen.words[i];
                }
            }
            detail::xoshiro_advance(gen);
        }
    }
    gen.words = acc;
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
