// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>

// Same body gate as every core/rng body (RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/impl/lemire_body.hpp>
#include <glintfx/core/rng/impl/word_draws_body.hpp>

// core/rng/impl/below_body.hpp - the unguarded bodies of core/rng/below.hpp. Precondition of the
// four: bound > 0, checked by the guards.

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

[[nodiscard]] GLINTFX_RNG_FN std::uint32_t rng_u32_below_unguarded(gltfx_pcg32 &gen,
                                                                   std::uint32_t bound) noexcept {
    return lemire_u32([&gen]() noexcept { return rng_word32(gen); }, bound);
}

[[nodiscard]] GLINTFX_RNG_FN std::uint32_t rng_u32_below_unguarded(gltfx_xoshiro256ss &gen,
                                                                   std::uint32_t bound) noexcept {
    rng_reject_stuck_state(gen);
    return lemire_u32([&gen]() noexcept { return rng_word32(gen); }, bound);
}

[[nodiscard]] GLINTFX_RNG_FN std::uint64_t rng_u64_below_unguarded(gltfx_pcg32 &gen,
                                                                   std::uint64_t bound) noexcept {
    return lemire_u64([&gen]() noexcept { return rng_word64(gen); }, bound);
}

[[nodiscard]] GLINTFX_RNG_FN std::uint64_t rng_u64_below_unguarded(gltfx_xoshiro256ss &gen,
                                                                   std::uint64_t bound) noexcept {
    rng_reject_stuck_state(gen);
    return lemire_u64([&gen]() noexcept { return rng_word64(gen); }, bound);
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
