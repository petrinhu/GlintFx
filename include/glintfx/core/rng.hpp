// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cassert>
#include <cstdint>

#include <glintfx/export.hpp>

// core/rng.hpp - RNG-PCG32, RNG-XOSHIRO and RNG-DIST (wave W9-D,
// GL-19/GL-20/GL-26): the core layer's pseudorandom generators for games. This
// header carries PCG-XSH-RR 64/32, SplitMix64 (the seeder), xoshiro256** (the
// high-volume generator), the seed derivation between them and the
// distributions.
//
// THE DECISION THIS HEADER FREEZES. PCG32 is the default for game, RPG, UI,
// loot and combat rolls. The layout (a 64-bit state and a 64-bit increment) and
// the signatures of seeding and drawing are the contract: a saved game stores
// the two fields, and a replay that restores them must produce the same
// numbers. The generator is not xorshift32, which was refused: its period is
// 2^32 - 1, it is linear over GF(2), it fails PractRand and BigCrush, its state
// equals its output, and it has no independent sequences. xoshiro256** exists
// for volume: 256 bits of state, a period of 2^256 - 1, and a jump of 2^128
// steps that gives a system a non-overlapping subsequence without a new seed.
// SplitMix64 only seeds: it turns one 64-bit seed into the words of a state and
// is not a game generator. The reference for the algorithms is the paper
// https://www.pcg-random.org/paper.html and the page https://prng.di.unimi.it/;
// the generators are written from their descriptions and nothing is copied from
// the reference implementations (GL-29).
//
// WHAT THIS IS NOT. It is not a cryptographic generator, and its output is
// predictable once a few values are seen: do not use it for a secret, a token,
// or a multiplayer drop that a client could forecast, and not for anti-cheat.
// Each game system (combat, loot, world generation, particles) owns its own
// instance, so one system's draws never shift another's sequence. The library
// has no global generator and no singleton.
//
// THREADS. A generator is a plain value with no internal lock. Two threads that
// share one instance must synchronize it; the library does not do that for
// them.
//
// SEEDS AND SEQUENCES. For sequences that must be independent, use distinct
// seeds, not only distinct streams: two streams under the same seed are a
// weaker guarantee than two seeds. Derive the seed of each child with
// gltfx_seed_derive(parent, id), which gives distinct seeds for distinct ids
// under one parent. Two different parents can still share a child seed only
// when they differ by a multiple of the SplitMix64 increment; with derived
// parents that chance is of the order of 2^-64 (a calculation on the increment,
// not a measurement).
//
// SUPPORTED TARGETS. The output is defined by integer arithmetic of fixed width
// on 64-bit unsigned values, so the same seed gives the same numbers wherever
// that arithmetic is the same. The state fields are stored in the host byte
// order: the supported targets are little-endian, and rng_test checks that at
// compile time. A save that must move between machines writes each field as a
// 64-bit little-endian integer.
//
// THE ALGORITHMS IN ONE PARAGRAPH, for the reader of the code and not for a
// guarantee: PCG advances the state by a multiplicative congruence whose
// increment is odd, and its output takes the high bits of the old state,
// xor-shifts them and rotates them by the top bits. xoshiro256** advances four
// 64-bit words by a linear map and scrambles the output by a multiply, a
// rotation and a second multiply; its jump applies a fixed polynomial of the
// same map. SplitMix64 adds an odd constant to a counter and mixes the result.
//
// DISTRIBUTIONS. The library defines its own, because the ones of the standard
// library may give different numbers from one implementation to another. An
// integer below a bound uses the nearly divisionless method of Lemire
// (https://arxiv.org/abs/1805.10941): the generator output is multiplied by the
// bound and the high half is the result, with rejection, so it has no modulo
// bias. The only remainder is the rare computation of the rejection threshold,
// taken from the bound and never from the generator output. A unit float takes
// the HIGH bits of one output (24 for float, 53 for double), so it is below 1.
// The 32-bit integer, the float and the Bernoulli draws use PCG32; the 64-bit
// integer and the double use xoshiro256**. Proved by: rng_test.
//
// PRECONDITIONS. A bound of zero, and a probability that is NaN or outside
// [0, 1], are caller errors. In a build of the caller without NDEBUG an
// assert() stops with a message that names the function. With NDEBUG the call
// is still total and defined, but the value is not a promise: it returns 0 for
// a zero bound, false for NaN or a negative probability, and true above 1.
// Proved by: rng_precondition_test.
//
// FORM. The structs are aggregates with public fields, so a saved state is
// copied field by field and a copy duplicates the state (that is the replay
// feature). The families do not convert into each other: a PCG32 state is never
// a xoshiro256** state. The functions are exported with GLINTFX_API and defined
// in the rng subfolder of this core layer, as the rest of core/ does.

namespace glintfx {

// State and increment of PCG-XSH-RR. The increment is always odd in effect:
// gltfx_pcg32_next forces bit 0 of the increment on every step, so a state
// restored by hand with an even increment still advances the same way.
struct gltfx_pcg32 {
    std::uint64_t state;
    std::uint64_t inc;
};

// Layout as contract, checked at compile time (sizeof 16, alignment 8,
// trivially copyable).
static_assert(sizeof(gltfx_pcg32) == 2 * sizeof(std::uint64_t),
              "gltfx_pcg32 footprint is frozen ABI, GL-19/GL-26 (RNG-PCG32)");
static_assert(alignof(gltfx_pcg32) == alignof(std::uint64_t),
              "gltfx_pcg32 alignment is frozen ABI, GL-19/GL-26 (RNG-PCG32)");

// Seeds a generator. The warm-up is the canonical one of the PCG paper: one
// step, add the seed to the state, one more step. The stream selects one of
// 2^63 sequences for the same seed.
[[nodiscard]] GLINTFX_API gltfx_pcg32 gltfx_pcg32_seeded(std::uint64_t seed,
                                                         std::uint64_t stream) noexcept;

// Advances the generator one step and returns 32 bits of output. Total: no
// argument can make it fail, and it allocates nothing.
[[nodiscard]] GLINTFX_API std::uint32_t gltfx_pcg32_next(gltfx_pcg32 &gen) noexcept;

// SplitMix64 state: one 64-bit counter. It is the seeder of xoshiro256** and
// the source of gltfx_seed_derive; it is not a game generator. Its state is the
// single field below.
struct gltfx_splitmix64 {
    std::uint64_t state;
};

static_assert(sizeof(gltfx_splitmix64) == sizeof(std::uint64_t),
              "gltfx_splitmix64 footprint is frozen ABI, GL-19/GL-26 (RNG-XOSHIRO)");
static_assert(alignof(gltfx_splitmix64) == alignof(std::uint64_t),
              "gltfx_splitmix64 alignment is frozen ABI, GL-19/GL-26 (RNG-XOSHIRO)");

// Advances the SplitMix64 counter one step and returns 64 bits of output. Total
// and allocation-free.
[[nodiscard]] GLINTFX_API std::uint64_t gltfx_splitmix64_next(gltfx_splitmix64 &gen) noexcept;

// Derives the seed of child `id` from `parent`: SplitMix64 output number id+1
// from a counter that starts at parent. For one parent, distinct ids give
// distinct seeds (the increment is odd), so siblings never share a seed. Pure
// and stateless. The eight children of the SplitMix64 reference seed
// 1477776061723855037 are that seed's own published SplitMix64 outputs
// (rng_test).
[[nodiscard]] GLINTFX_API std::uint64_t gltfx_seed_derive(std::uint64_t parent,
                                                          std::uint64_t id) noexcept;

// xoshiro256** state: four 64-bit words in the order w0..w3. The words are the
// layout; a saved state copies them. The all-zero state is not a legal
// xoshiro256** state; the public seeder never produces it (the atom that
// guarantees this is internal).
struct gltfx_xoshiro256ss {
    std::array<std::uint64_t, 4> words;
};

static_assert(sizeof(gltfx_xoshiro256ss) == 4 * sizeof(std::uint64_t),
              "gltfx_xoshiro256ss footprint is frozen ABI, GL-19/GL-26 (RNG-XOSHIRO)");
static_assert(alignof(gltfx_xoshiro256ss) == alignof(std::uint64_t),
              "gltfx_xoshiro256ss alignment is frozen ABI, GL-19/GL-26 (RNG-XOSHIRO)");

// Seeds a xoshiro256** state from one 64-bit seed: the words are four
// SplitMix64 outputs from the seed, in order w0..w3, as the authors recommend
// for a 64-bit seed.
[[nodiscard]] GLINTFX_API gltfx_xoshiro256ss gltfx_xoshiro256ss_seeded(std::uint64_t seed) noexcept;

// Advances the generator one step and returns 64 bits of output. Total and
// allocation-free.
[[nodiscard]] GLINTFX_API std::uint64_t gltfx_xoshiro256ss_next(gltfx_xoshiro256ss &gen) noexcept;

// Advances the generator by 2^128 steps in one call, so one generator yields
// 2^128 subsequences that never overlap in practice. Two generators from the
// same state that both jump stay equal.
GLINTFX_API void gltfx_xoshiro256ss_jump(gltfx_xoshiro256ss &gen) noexcept;

// The exported halves of the guarded distributions below. Not for callers: call
// the inline functions, which carry the precondition in the caller's build.
namespace detail {
[[nodiscard]] GLINTFX_API std::uint32_t gltfx_rng_u32_below_impl(gltfx_pcg32 &gen,
                                                                 std::uint32_t bound) noexcept;
[[nodiscard]] GLINTFX_API std::uint64_t gltfx_rng_u64_below_impl(gltfx_xoshiro256ss &gen,
                                                                 std::uint64_t bound) noexcept;
[[nodiscard]] GLINTFX_API bool gltfx_rng_bernoulli_impl(gltfx_pcg32 &gen,
                                                        float probability) noexcept;
} // namespace detail

// An integer in [0, bound) without modulo bias. Precondition: bound > 0.
[[nodiscard]] inline std::uint32_t gltfx_rng_u32_below(gltfx_pcg32 &gen,
                                                       std::uint32_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u32_below: the bound must be greater than zero");
    return detail::gltfx_rng_u32_below_impl(gen, bound);
}

// The 64-bit form of gltfx_rng_u32_below. Precondition: bound > 0.
[[nodiscard]] inline std::uint64_t gltfx_rng_u64_below(gltfx_xoshiro256ss &gen,
                                                       std::uint64_t bound) noexcept {
    assert((bound != 0u) && "gltfx_rng_u64_below: the bound must be greater than zero");
    return detail::gltfx_rng_u64_below_impl(gen, bound);
}

// A float in [0, 1) from the 24 high bits of one PCG32 output.
[[nodiscard]] GLINTFX_API float gltfx_rng_f32_unit(gltfx_pcg32 &gen) noexcept;

// A double in [0, 1) from the 53 high bits of one xoshiro256** output.
[[nodiscard]] GLINTFX_API double gltfx_rng_f64_unit(gltfx_xoshiro256ss &gen) noexcept;

// True with the given probability: a unit float drawn from gen is below it, so 0
// is never true and 1 is always true. Draws one output. Precondition:
// 0 <= probability <= 1.
[[nodiscard]] inline bool gltfx_rng_bernoulli(gltfx_pcg32 &gen, float probability) noexcept {
    assert((probability >= 0.0F && probability <= 1.0F) &&
           "gltfx_rng_bernoulli: the probability must be in [0, 1]");
    return detail::gltfx_rng_bernoulli_impl(gen, probability);
}

} // namespace glintfx
