// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rng/mode.hpp>

// Compiled mode defines these functions only in the library's own unit, which sets
// GLINTFX_RNG_LIBRARY_UNIT (set by the library's rng sources). Any other unit that includes
// this body (the header hygiene test) gets nothing, so it cannot shadow the library's
// definitions (ODR, RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/mul_hi64.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/unit_from_bits.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/impl/distributions_body.hpp - the bodies of the unit draws and of the unguarded bounded
// and Bernoulli draws. The guards with the asserts are in core/rng/distributions.hpp. Included by
// that header in header-only mode and by the library's distributions unit in compiled mode.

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
// Header-only here; compiled once in the library's distributions unit.
namespace glintfx {
GLINTFX_RNG_NS_BEGIN

// A float in [0, 1) from the 24 high bits of one PCG32 output.
[[nodiscard]] GLINTFX_RNG_FN float gltfx_rng_f32_unit(gltfx_pcg32 &gen) noexcept {
    return detail::unit_f32_from_bits(gltfx_pcg32_next(gen));
}

// A double in [0, 1) from the 53 high bits of one xoshiro256** output.
[[nodiscard]] GLINTFX_RNG_FN double gltfx_rng_f64_unit(gltfx_xoshiro256ss &gen) noexcept {
    return detail::unit_f64_from_bits(gltfx_xoshiro256ss_next(gen));
}

GLINTFX_RNG_NS_END

namespace detail {
GLINTFX_RNG_NS_BEGIN

// Precondition: bound > 0 (checked by the guard in distributions.hpp).
[[nodiscard]] GLINTFX_RNG_FN std::uint32_t rng_u32_below_unguarded(gltfx_pcg32 &gen,
                                                                   std::uint32_t bound) noexcept {
    std::uint64_t product = std::uint64_t{gltfx_pcg32_next(gen)} * bound;
    auto low = static_cast<std::uint32_t>(product);
    if (low < bound) {
        // The one remainder, of the bound and never of the generator output: the rare path.
        const std::uint32_t threshold = (std::uint32_t{0} - bound) % bound;
        while (low < threshold) {
            product = std::uint64_t{gltfx_pcg32_next(gen)} * bound;
            low = static_cast<std::uint32_t>(product);
        }
    }
    return static_cast<std::uint32_t>(product >> 32u);
}

// Precondition: bound > 0 (checked by the guard in distributions.hpp). A generator in the
// all-zero state is first given the state the seeding rule gives four zero words.
[[nodiscard]] GLINTFX_RNG_FN std::uint64_t rng_u64_below_unguarded(gltfx_xoshiro256ss &gen,
                                                                   std::uint64_t bound) noexcept {
    gen = xoshiro_state_from_words(gen.words[0], gen.words[1], gen.words[2], gen.words[3]);
    std::uint64_t draw = gltfx_xoshiro256ss_next(gen);
    std::uint64_t low = draw * bound;
    if (low < bound) {
        const std::uint64_t threshold = (std::uint64_t{0} - bound) % bound;
        while (low < threshold) {
            draw = gltfx_xoshiro256ss_next(gen);
            low = draw * bound;
        }
    }
    return mul_hi64(draw, bound);
}

// Precondition: 0 <= probability <= 1 (checked by the guard in distributions.hpp).
[[nodiscard]] GLINTFX_RNG_FN bool rng_bernoulli_unguarded(gltfx_pcg32 &gen,
                                                          float probability) noexcept {
    // A NaN or negative probability is never above the unit value; one above 1 always is.
    return gltfx_rng_f32_unit(gen) < probability;
}

GLINTFX_RNG_NS_END
} // namespace detail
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
