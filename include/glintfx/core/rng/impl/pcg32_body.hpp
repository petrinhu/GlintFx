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

// core/rng/impl/pcg32_body.hpp - the body of the PCG-XSH-RR functions. Included by pcg32.hpp in
// header-only mode and by the library's pcg32 unit in compiled mode: one text, two spellings.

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
// Header-only here; compiled once in the library's pcg32 unit.
namespace glintfx {
GLINTFX_RNG_NS_BEGIN

// Advances the generator one step and returns 32 bits of output. Total: no
// argument can make it fail, and it allocates nothing.
[[nodiscard]] GLINTFX_RNG_FN std::uint32_t gltfx_pcg32_next(gltfx_pcg32 &gen) noexcept {
    const std::uint64_t old_state = gen.state;
    // D-RNG-2: bit 0 of the increment is forced on every step.
    gen.state = old_state * detail::k_pcg_multiplier + (gen.inc | 1u);

    // XSH-RR output: xor-shift the high bits, then rotate by the top bits of the old state. The
    // rotation is written without a negated unsigned count, so no compiler warns about it (C4146).
    const auto xorshifted = static_cast<std::uint32_t>(((old_state >> 18u) ^ old_state) >> 27u);
    const auto rotation = static_cast<std::uint32_t>(old_state >> 59u);
    return (xorshifted >> rotation) | (xorshifted << ((32u - rotation) & 31u));
}

// Seeds a generator. The warm-up is the canonical one of the PCG paper: one
// step, add the seed to the state, one more step. The stream selects one of
// 2^63 sequences for the same seed.
[[nodiscard]] GLINTFX_RNG_FN gltfx_pcg32 gltfx_pcg32_seeded(std::uint64_t seed,
                                                            std::uint64_t stream) noexcept {
    gltfx_pcg32 gen{0u, (stream << 1) | 1u};
    (void)gltfx_pcg32_next(gen);
    gen.state += seed;
    (void)gltfx_pcg32_next(gen);
    return gen;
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
