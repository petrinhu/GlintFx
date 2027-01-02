// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>

// core/rng/splitmix64.hpp - SplitMix64, the seeder, and the seed derivation, written from the
// public description of Blackman and Vigna (https://prng.di.unimi.it/; nothing copied).
// Part of core/rng.hpp. The bodies are in core/rng/impl/splitmix64_body.hpp.

namespace glintfx {

// SplitMix64 state: one 64-bit counter. It is the seeder of xoshiro256** and
// the source of gltfx_seed_derive; it is not a game generator. Its state is the
// single field below.
struct gltfx_splitmix64 {
    std::uint64_t state;

    [[nodiscard]] friend bool operator==(const gltfx_splitmix64 &,
                                         const gltfx_splitmix64 &) noexcept = default;
};

static_assert(sizeof(gltfx_splitmix64) == sizeof(std::uint64_t),
              "gltfx_splitmix64's size is part of the binary interface: changing it breaks "
              "programs built against an earlier release");
static_assert(alignof(gltfx_splitmix64) == alignof(std::uint64_t),
              "gltfx_splitmix64's alignment is part of the binary interface: changing it breaks "
              "programs built against an earlier release");

namespace detail {

// The odd increment of the counter: the golden-ratio constant of 2^64.
inline constexpr std::uint64_t k_splitmix_gamma = 0x9e3779b97f4a7c15ULL;

// The output mixer: two multiply-xorshift rounds. It is a bijection of the
// 64-bit counter, which is why four zero output words cannot come out of the
// public seeder.
[[nodiscard]] inline std::uint64_t splitmix_mix(std::uint64_t z) noexcept {
    z = (z ^ (z >> 30u)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27u)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31u);
}

} // namespace detail

} // namespace glintfx

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx {
// Advances the SplitMix64 counter one step and returns 64 bits of output. Total
// and allocation-free.
[[nodiscard]] GLINTFX_API std::uint64_t gltfx_splitmix64_next(gltfx_splitmix64 &gen) noexcept;

// Derives the seed of child `id` from `parent` (SplitMix64 output number id+1). Pure and
// stateless. Proved by: rng_test.
[[nodiscard]] GLINTFX_API std::uint64_t gltfx_seed_derive(std::uint64_t parent,
                                                          std::uint64_t id) noexcept;
} // namespace glintfx
#else
#include <glintfx/core/rng/impl/splitmix64_body.hpp>
#endif
