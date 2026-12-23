// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/core/rng.hpp>

// PCG-XSH-RR 64/32, written from the description in the PCG paper (GL-29: nothing copied).
namespace glintfx {

namespace {

// Multiplier of the 64-bit linear congruence that drives the state (the paper's constant).
constexpr std::uint64_t k_pcg_multiplier = 6364136223846793005ULL;

} // namespace

gltfx_pcg32 gltfx_pcg32_seeded(std::uint64_t seed, std::uint64_t stream) noexcept {
    gltfx_pcg32 gen{0u, (stream << 1) | 1u};
    (void)gltfx_pcg32_next(gen);
    gen.state += seed;
    (void)gltfx_pcg32_next(gen);
    return gen;
}

std::uint32_t gltfx_pcg32_next(gltfx_pcg32 &gen) noexcept {
    const std::uint64_t old_state = gen.state;
    // D-RNG-2: bit 0 of the increment is forced on every step, so an even increment restored by
    // hand still advances the same way as its odd neighbour.
    gen.state = old_state * k_pcg_multiplier + (gen.inc | 1u);

    // XSH-RR output: xor-shift the high bits, then rotate by the top bits of the old state. The
    // rotation is written without a negated unsigned count, so no compiler warns about it (C4146).
    const auto xorshifted = static_cast<std::uint32_t>(((old_state >> 18u) ^ old_state) >> 27u);
    const auto rotation = static_cast<std::uint32_t>(old_state >> 59u);
    return (xorshifted >> rotation) | (xorshifted << ((32u - rotation) & 31u));
}

} // namespace glintfx
