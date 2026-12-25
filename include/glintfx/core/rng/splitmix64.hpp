// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// core/rng/splitmix64.hpp - SplitMix64, the seeder, and the seed derivation, written from the
// public description of Blackman and Vigna (https://prng.di.unimi.it/; GL-29: nothing copied).
// Part of core/rng.hpp.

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
              "gltfx_splitmix64 footprint is frozen ABI, GL-19/GL-26 (RNG-XOSHIRO)");
static_assert(alignof(gltfx_splitmix64) == alignof(std::uint64_t),
              "gltfx_splitmix64 alignment is frozen ABI, GL-19/GL-26 (RNG-XOSHIRO)");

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

// Advances the SplitMix64 counter one step and returns 64 bits of output. Total
// and allocation-free.
[[nodiscard]] inline std::uint64_t gltfx_splitmix64_next(gltfx_splitmix64 &gen) noexcept {
    gen.state += detail::k_splitmix_gamma;
    return detail::splitmix_mix(gen.state);
}

// Derives the seed of child `id` from `parent`: SplitMix64 output number id+1
// from a counter that starts at parent. For one parent, distinct ids give
// distinct seeds (the increment is odd), so siblings never share a seed. Pure
// and stateless. The eight children of the SplitMix64 reference seed
// 1477776061723855037 are that seed's own published SplitMix64 outputs
// (rng_test).
[[nodiscard]] inline std::uint64_t gltfx_seed_derive(std::uint64_t parent,
                                                     std::uint64_t id) noexcept {
    // The +1 keeps child 0 off the parent's own counter position (D-OS-2).
    return detail::splitmix_mix(parent + (id + 1u) * detail::k_splitmix_gamma);
}

} // namespace glintfx
