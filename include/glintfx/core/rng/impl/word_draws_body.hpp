// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>

// Same body gate as every core/rng body (RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/impl/words.hpp>
#include <glintfx/core/rng/impl/xoshiro_state.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/impl/word_draws_body.hpp - one word of 32 or of 64 bits from each generator, and what
// each one does before a draw that may be repeated. Internal helpers: never exported.

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif
// NOLINTBEGIN(misc-definitions-in-headers) reason: one body, two modes (RNG-COMPILED-FN).
namespace glintfx::detail {
GLINTFX_RNG_NS_BEGIN

[[nodiscard]] inline std::uint32_t rng_word32(gltfx_pcg32 &gen) noexcept {
    return gltfx_pcg32_next(gen);
}

// The high half of one output.
[[nodiscard]] inline std::uint32_t rng_word32(gltfx_xoshiro256ss &gen) noexcept {
    return high_word(gltfx_xoshiro256ss_next(gen));
}

// Two outputs, the first one is the high half.
[[nodiscard]] inline std::uint64_t rng_word64(gltfx_pcg32 &gen) noexcept {
    const std::uint32_t high = gltfx_pcg32_next(gen);
    const std::uint32_t low = gltfx_pcg32_next(gen);
    return join_words(high, low);
}

[[nodiscard]] inline std::uint64_t rng_word64(gltfx_xoshiro256ss &gen) noexcept {
    return gltfx_xoshiro256ss_next(gen);
}

// PCG32 has no state that loops.
inline void rng_reject_stuck_state(gltfx_pcg32 & /*gen*/) noexcept {}

// The all-zero xoshiro256** state (a value-initialized struct) is given the state the seeding rule
// gives four zero words, or a rejecting bound would never return.
inline void rng_reject_stuck_state(gltfx_xoshiro256ss &gen) noexcept {
    gen = xoshiro_state_from_words(gen.words[0], gen.words[1], gen.words[2], gen.words[3]);
}

GLINTFX_RNG_NS_END
} // namespace glintfx::detail
// NOLINTEND(misc-definitions-in-headers) reason: closes the shared-body block above.
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
#endif // body gate (GLINTFX_RNG_LIBRARY_UNIT)
