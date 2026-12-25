// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/rng/splitmix64.hpp>
#include <glintfx/core/rng/xoshiro_state.hpp>

// core/rng/xoshiro256ss.hpp - xoshiro256**, the high-volume generator, written from the public
// description of Blackman and Vigna (https://prng.di.unimi.it/; GL-29: nothing copied). Part of
// core/rng.hpp.

namespace glintfx {

namespace detail {

// The jump polynomial of 2^128 steps, from the same description: one bit per step, four words.
inline constexpr std::array<std::uint64_t, 4> k_jump_polynomial = {
    0x180ec6d33cfd0abaULL, 0xd5a61266f0c9392cULL, 0xa9582618e03fc9aaULL, 0x39abdc4529b1661cULL};

[[nodiscard]] inline std::uint64_t rotl64(std::uint64_t x, unsigned k) noexcept {
    return (x << k) | (x >> (64u - k));
}

// One step of the linear state transition; the output of the step is not needed by the jump.
inline void xoshiro_advance(gltfx_xoshiro256ss &gen) noexcept {
    auto &s = gen.words;
    const std::uint64_t t = s[1] << 17u;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl64(s[3], 45u);
}

} // namespace detail

// Seeds a xoshiro256** state from one 64-bit seed: the words are four
// SplitMix64 outputs from the seed, in order w0..w3, as the authors recommend
// for a 64-bit seed.
[[nodiscard]] inline gltfx_xoshiro256ss gltfx_xoshiro256ss_seeded(std::uint64_t seed) noexcept {
    gltfx_splitmix64 sm{seed};
    const std::uint64_t w0 = gltfx_splitmix64_next(sm);
    const std::uint64_t w1 = gltfx_splitmix64_next(sm);
    const std::uint64_t w2 = gltfx_splitmix64_next(sm);
    const std::uint64_t w3 = gltfx_splitmix64_next(sm);
    return detail::xoshiro_state_from_words(w0, w1, w2, w3);
}

// Advances the generator one step and returns 64 bits of output. Total and
// allocation-free.
[[nodiscard]] inline std::uint64_t gltfx_xoshiro256ss_next(gltfx_xoshiro256ss &gen) noexcept {
    const std::uint64_t result = detail::rotl64(gen.words[1] * 5u, 7u) * 9u;
    detail::xoshiro_advance(gen);
    return result;
}

// Advances the generator by 2^128 steps in one call, so one generator yields
// 2^128 subsequences that never overlap in practice. Two generators from the
// same state that both jump stay equal.
inline void gltfx_xoshiro256ss_jump(gltfx_xoshiro256ss &gen) noexcept {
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

} // namespace glintfx
