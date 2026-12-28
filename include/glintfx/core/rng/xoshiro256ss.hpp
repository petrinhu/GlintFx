// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>
#include <glintfx/core/rng/impl/xoshiro_state.hpp>
#include <glintfx/core/rng/splitmix64.hpp>

// core/rng/xoshiro256ss.hpp - xoshiro256**, the high-volume generator, written from the public
// description of Blackman and Vigna (https://prng.di.unimi.it/; GL-29: nothing copied). Part of
// core/rng.hpp. The bodies are in core/rng/impl/xoshiro256ss_body.hpp.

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

} // namespace glintfx

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx {
// Seeds a xoshiro256** state from one 64-bit seed (four SplitMix64 outputs, w0..w3).
[[nodiscard]] GLINTFX_API gltfx_xoshiro256ss gltfx_xoshiro256ss_seeded(std::uint64_t seed) noexcept;

// Advances the generator one step and returns 64 bits of output.
[[nodiscard]] GLINTFX_API std::uint64_t gltfx_xoshiro256ss_next(gltfx_xoshiro256ss &gen) noexcept;

// Advances the generator by 2^128 steps in one call.
GLINTFX_API void gltfx_xoshiro256ss_jump(gltfx_xoshiro256ss &gen) noexcept;
} // namespace glintfx
#else
#include <glintfx/core/rng/impl/xoshiro256ss_body.hpp>
#endif
