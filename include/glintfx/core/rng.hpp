// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include <glintfx/export.hpp>

// core/rng.hpp - RNG-PCG32 (wave W9-D, GL-19/GL-20/GL-26): the core layer's pseudorandom
// generator for games. This slice carries PCG-XSH-RR 64/32 only; the other generators and the
// distributions join this same header in later slices.
//
// THE DECISION THIS HEADER FREEZES. PCG32 is the default for game, RPG, UI, loot and combat
// rolls. The layout (a 64-bit state and a 64-bit increment) and the signatures of seeding and
// drawing are the contract: a saved game stores the two fields, and a replay that restores them
// must produce the same numbers. The generator is not xorshift32, which was refused: its period
// is 2^32 - 1, it is linear over GF(2), it fails PractRand and BigCrush, its state equals its
// output, and it has no independent sequences. The reference for the algorithm is the paper
// https://www.pcg-random.org/paper.html; the generator is written from its description and
// nothing is copied from the reference implementation (GL-29).
//
// WHAT THIS IS NOT. It is not a cryptographic generator (GL-29 forbids using it for anything
// that an adversary may predict): do not use it for a secret, a token, or a multiplayer drop that
// a client could forecast. Each game system (combat, loot, world generation, particles) owns its
// own instance, so one system's draws never shift another's sequence. The library has no global
// generator and no singleton.
//
// THREADS. A generator is a plain value with no internal lock. Two threads that share one
// instance must synchronize it; the library does not do that for them.
//
// SEEDS AND SEQUENCES. For sequences that must be independent, use distinct seeds, not only
// distinct streams: two streams under the same seed are a weaker guarantee than two seeds.
//
// SUPPORTED TARGETS. The output is defined by integer arithmetic of fixed width on 64-bit
// unsigned values, so the same seed and stream give the same numbers wherever that arithmetic is
// the same. The golden vector of rng_test is the check on each target that builds the library.
//
// THE ALGORITHM IN ONE PARAGRAPH, for the reader of the code and not for a guarantee: the state
// advances by a multiplicative congruence whose increment is odd; the output takes the high bits
// of the old state, xor-shifts them, and rotates them by the top bits of the old state.
//
// FORM. The structs are aggregates with public fields, so a saved state is copied field by field
// and a copy duplicates the state (that is the replay feature). The functions are exported with
// GLINTFX_API and defined in the rng subfolder of this core layer, as the rest of core/ does.

namespace glintfx {

// State and increment of PCG-XSH-RR. The increment is always odd in effect: gltfx_pcg32_next
// forces bit 0 of the increment on every step, so a state restored by hand with an even increment
// still advances the same way.
struct gltfx_pcg32 {
    std::uint64_t state;
    std::uint64_t inc;
};

// Layout as contract, checked at compile time (sizeof 16, alignment 8, trivially copyable).
static_assert(sizeof(gltfx_pcg32) == 2 * sizeof(std::uint64_t),
              "gltfx_pcg32 footprint is frozen ABI, GL-19/GL-26 (RNG-PCG32)");
static_assert(alignof(gltfx_pcg32) == alignof(std::uint64_t),
              "gltfx_pcg32 alignment is frozen ABI, GL-19/GL-26 (RNG-PCG32)");

// Seeds a generator. The warm-up is the canonical one of the PCG paper: one step, add the seed to
// the state, one more step. The stream selects one of 2^63 sequences for the same seed.
[[nodiscard]] GLINTFX_API gltfx_pcg32 gltfx_pcg32_seeded(std::uint64_t seed,
                                                         std::uint64_t stream) noexcept;

// Advances the generator one step and returns 32 bits of output. Total: no argument can make it
// fail, and it allocates nothing.
[[nodiscard]] GLINTFX_API std::uint32_t gltfx_pcg32_next(gltfx_pcg32 &gen) noexcept;

} // namespace glintfx
