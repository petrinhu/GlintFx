// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/core/rng.hpp>

#include "mul_hi64.hpp"
#include "unit_from_bits.hpp"

// The distributions of core/rng.hpp. The bounded draws are written from D. Lemire, "Fast Random
// Integer Generation in an Interval" (https://arxiv.org/abs/1805.10941); nothing is copied
// (GL-29). A zero bound falls through both methods: the low half of the product is never below
// zero, so no remainder is taken and the result is 0.

namespace glintfx {

namespace detail {

std::uint32_t gltfx_rng_u32_below_impl(gltfx_pcg32 &gen, std::uint32_t bound) noexcept {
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

std::uint64_t gltfx_rng_u64_below_impl(gltfx_xoshiro256ss &gen, std::uint64_t bound) noexcept {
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

// A NaN or negative probability is never above the unit value, and one above 1 always is.
bool gltfx_rng_bernoulli_impl(gltfx_pcg32 &gen, float probability) noexcept {
    return gltfx_rng_f32_unit(gen) < probability;
}

} // namespace detail

float gltfx_rng_f32_unit(gltfx_pcg32 &gen) noexcept {
    return unit_f32_from_bits(gltfx_pcg32_next(gen));
}

double gltfx_rng_f64_unit(gltfx_xoshiro256ss &gen) noexcept {
    return unit_f64_from_bits(gltfx_xoshiro256ss_next(gen));
}

} // namespace glintfx
