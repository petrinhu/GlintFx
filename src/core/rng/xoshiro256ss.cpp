// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>

#include <glintfx/core/rng.hpp>

#include "core/rng/xoshiro_state.hpp"

// xoshiro256**, written from the public description of Blackman and Vigna
// (GL-29: nothing copied).
namespace glintfx {

namespace {

// The jump polynomial of 2^128 steps, from the same description: one bit per
// step, four words.
constexpr std::uint64_t k_jump_polynomial[4] = {0x180ec6d33cfd0abaULL, 0xd5a61266f0c9392cULL,
                                                0xa9582618e03fc9aaULL, 0x39abdc4529b1661cULL};

std::uint64_t rotl64(std::uint64_t x, unsigned k) noexcept { return (x << k) | (x >> (64u - k)); }

// One step of the linear state transition; the output of the step is not needed
// by the jump.
void advance(gltfx_xoshiro256ss &gen) noexcept {
    auto &s = gen.words;
    const std::uint64_t t = s[1] << 17u;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl64(s[3], 45u);
}

} // namespace

gltfx_xoshiro256ss gltfx_xoshiro256ss_seeded(std::uint64_t seed) noexcept {
    gltfx_splitmix64 sm{seed};
    const std::uint64_t w0 = gltfx_splitmix64_next(sm);
    const std::uint64_t w1 = gltfx_splitmix64_next(sm);
    const std::uint64_t w2 = gltfx_splitmix64_next(sm);
    const std::uint64_t w3 = gltfx_splitmix64_next(sm);
    return xoshiro_state_from_words(w0, w1, w2, w3);
}

std::uint64_t gltfx_xoshiro256ss_next(gltfx_xoshiro256ss &gen) noexcept {
    const std::uint64_t result = rotl64(gen.words[1] * 5u, 7u) * 9u;
    advance(gen);
    return result;
}

void gltfx_xoshiro256ss_jump(gltfx_xoshiro256ss &gen) noexcept {
    // Accumulate the state reached at every set bit of the polynomial, then adopt
    // the accumulation.
    std::uint64_t acc[4] = {0u, 0u, 0u, 0u};
    for (const std::uint64_t word : k_jump_polynomial) {
        for (unsigned bit = 0; bit < 64u; ++bit) {
            if ((word >> bit) & 1u) {
                for (std::size_t i = 0; i < 4; ++i) {
                    acc[i] ^= gen.words[i];
                }
            }
            advance(gen);
        }
    }
    for (std::size_t i = 0; i < 4; ++i) {
        gen.words[i] = acc[i];
    }
}

} // namespace glintfx
