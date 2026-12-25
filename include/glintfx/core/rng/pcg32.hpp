// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <type_traits>

// core/rng/pcg32.hpp - PCG-XSH-RR 64/32, the default generator for games, written from the
// description in the PCG paper (https://www.pcg-random.org/paper.html; GL-29: nothing copied).
// Part of core/rng.hpp, which holds the contract of the whole module.

namespace glintfx {

// State and increment of PCG-XSH-RR. The increment is always odd in effect:
// gltfx_pcg32_next forces bit 0 of the increment on every step, so a state
// restored by hand with an even increment still advances the same way.
struct gltfx_pcg32 {
    std::uint64_t state;
    std::uint64_t inc;

    // Equal states give the same sequence, so bit 0 of the increment, which
    // gltfx_pcg32_next forces, does not count. Proved by: rng_standalone_test.
    [[nodiscard]] friend bool operator==(const gltfx_pcg32 &a, const gltfx_pcg32 &b) noexcept {
        return a.state == b.state && (a.inc | 1u) == (b.inc | 1u);
    }
};

// Layout as contract, checked at compile time (sizeof 16, alignment 8,
// trivially copyable).
static_assert(sizeof(gltfx_pcg32) == 2 * sizeof(std::uint64_t),
              "gltfx_pcg32 footprint is frozen ABI, GL-19/GL-26 (RNG-PCG32)");
static_assert(alignof(gltfx_pcg32) == alignof(std::uint64_t),
              "gltfx_pcg32 alignment is frozen ABI, GL-19/GL-26 (RNG-PCG32)");
static_assert(std::is_trivially_copyable_v<gltfx_pcg32>,
              "gltfx_pcg32 must stay trivially copyable, frozen ABI, GL-19/GL-26 (RNG-PCG32)");

namespace detail {
// Multiplier of the 64-bit linear congruence that drives the state (the paper's constant).
inline constexpr std::uint64_t k_pcg_multiplier = 6364136223846793005ULL;
} // namespace detail

// Advances the generator one step and returns 32 bits of output. Total: no
// argument can make it fail, and it allocates nothing.
[[nodiscard]] inline std::uint32_t gltfx_pcg32_next(gltfx_pcg32 &gen) noexcept {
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
[[nodiscard]] inline gltfx_pcg32 gltfx_pcg32_seeded(std::uint64_t seed,
                                                    std::uint64_t stream) noexcept {
    gltfx_pcg32 gen{0u, (stream << 1) | 1u};
    (void)gltfx_pcg32_next(gen);
    gen.state += seed;
    (void)gltfx_pcg32_next(gen);
    return gen;
}

} // namespace glintfx
