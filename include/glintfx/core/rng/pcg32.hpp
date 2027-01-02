// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <type_traits>

#include <glintfx/core/rng/impl/mode.hpp>

// core/rng/pcg32.hpp - PCG-XSH-RR 64/32, the default generator for games, written from the
// description in the PCG paper (https://www.pcg-random.org/paper.html; nothing copied).
// Part of core/rng.hpp, which holds the contract of the whole module. The bodies are in
// core/rng/impl/pcg32_body.hpp: compiled once into the library, or inline here (rng/impl/mode.hpp).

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
              "gltfx_pcg32's size is part of the binary interface: changing it breaks programs "
              "built against an earlier release");
static_assert(alignof(gltfx_pcg32) == alignof(std::uint64_t),
              "gltfx_pcg32's alignment is part of the binary interface: changing it breaks "
              "programs built against an earlier release");
static_assert(std::is_trivially_copyable_v<gltfx_pcg32>,
              "gltfx_pcg32 must stay trivially copyable, so a generator can be passed by value "
              "across the shared library boundary");

namespace detail {
// Multiplier of the 64-bit linear congruence that drives the state (the paper's constant).
inline constexpr std::uint64_t k_pcg_multiplier = 6364136223846793005ULL;
} // namespace detail

} // namespace glintfx

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx {
// Advances the generator one step and returns 32 bits of output. Total: no
// argument can make it fail, and it allocates nothing.
[[nodiscard]] GLINTFX_API std::uint32_t gltfx_pcg32_next(gltfx_pcg32 &gen) noexcept;

// Seeds a generator (PCG paper warm-up). The stream selects one of 2^63 sequences.
[[nodiscard]] GLINTFX_API gltfx_pcg32 gltfx_pcg32_seeded(std::uint64_t seed,
                                                         std::uint64_t stream) noexcept;
} // namespace glintfx
#else
#include <glintfx/core/rng/impl/pcg32_body.hpp>
#endif
