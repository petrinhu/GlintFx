// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/core/rng.hpp>

// SplitMix64, written from the public description of Blackman and Vigna (GL-29:
// nothing copied).
namespace glintfx {

namespace {

// The odd increment of the counter: the golden-ratio constant of 2^64.
constexpr std::uint64_t k_splitmix_gamma = 0x9e3779b97f4a7c15ULL;

// The output mixer: two multiply-xorshift rounds. It is a bijection of the
// 64-bit counter, which is why four zero output words cannot come out of the
// public seeder.
std::uint64_t splitmix_mix(std::uint64_t z) noexcept {
    z = (z ^ (z >> 30u)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27u)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31u);
}

} // namespace

std::uint64_t gltfx_splitmix64_next(gltfx_splitmix64 &gen) noexcept {
    gen.state += k_splitmix_gamma;
    return splitmix_mix(gen.state);
}

std::uint64_t gltfx_seed_derive(std::uint64_t parent, std::uint64_t id) noexcept {
    // Output number id+1 from a counter that starts at parent (D-OS-2). The +1
    // keeps child 0 off the parent's own counter position.
    return splitmix_mix(parent + (id + 1u) * k_splitmix_gamma);
}

} // namespace glintfx
