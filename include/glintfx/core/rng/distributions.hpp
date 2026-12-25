// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>
#include <cstdint>

#include <glintfx/core/rng/mul_hi64.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/unit_from_bits.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/distributions.hpp - the distributions of core/rng.hpp. The bounded draws are written
// from D. Lemire, "Fast Random Integer Generation in an Interval"
// (https://arxiv.org/abs/1805.10941); nothing is copied (GL-29). A zero bound falls through both
// methods: the low half of the product is never below zero, so no remainder is taken and the
// result is 0.

namespace glintfx {

// An integer in [0, bound) without modulo bias. Precondition: bound > 0.
[[nodiscard]] inline std::uint32_t gltfx_rng_u32_below(gltfx_pcg32 &gen,
                                                       std::uint32_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u32_below: the bound must be greater than zero");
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

// The 64-bit form of gltfx_rng_u32_below. Precondition: bound > 0. A generator
// in the all-zero state (a value-initialized struct) is first given the state
// the seeding rule gives four zero words, or a rejecting bound would never
// return. Proved by: rng_test.
[[nodiscard]] inline std::uint64_t gltfx_rng_u64_below(gltfx_xoshiro256ss &gen,
                                                       std::uint64_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u64_below: the bound must be greater than zero");
    gen = detail::xoshiro_state_from_words(gen.words[0], gen.words[1], gen.words[2], gen.words[3]);
    std::uint64_t draw = gltfx_xoshiro256ss_next(gen);
    std::uint64_t low = draw * bound;
    if (low < bound) {
        const std::uint64_t threshold = (std::uint64_t{0} - bound) % bound;
        while (low < threshold) {
            draw = gltfx_xoshiro256ss_next(gen);
            low = draw * bound;
        }
    }
    return detail::mul_hi64(draw, bound);
}

// A float in [0, 1) from the 24 high bits of one PCG32 output.
[[nodiscard]] inline float gltfx_rng_f32_unit(gltfx_pcg32 &gen) noexcept {
    return detail::unit_f32_from_bits(gltfx_pcg32_next(gen));
}

// A double in [0, 1) from the 53 high bits of one xoshiro256** output.
[[nodiscard]] inline double gltfx_rng_f64_unit(gltfx_xoshiro256ss &gen) noexcept {
    return detail::unit_f64_from_bits(gltfx_xoshiro256ss_next(gen));
}

// True with the given probability: a unit float drawn from gen is below it, so 0
// is never true and 1 is always true. Draws one output. Precondition:
// 0 <= probability <= 1.
[[nodiscard]] inline bool gltfx_rng_bernoulli(gltfx_pcg32 &gen, float probability) noexcept {
    assert((probability >= 0.0F && probability <= 1.0F) &&
           "gltfx_rng_bernoulli: the probability must be in [0, 1]");
    // A NaN or negative probability is never above the unit value; one above 1 always is.
    return gltfx_rng_f32_unit(gen) < probability;
}

} // namespace glintfx
