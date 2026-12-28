// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/rng/distributions.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/splitmix64.hpp>
#include <glintfx/core/rng/state_bytes.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng.hpp - RNG-PCG32, RNG-XOSHIRO, RNG-DIST and RNG-SO-CABECALHO (wave
// W9-D, GL-19/GL-20/GL-26): the core layer's pseudorandom generators for games.
// This header carries PCG-XSH-RR 64/32, SplitMix64 (the seeder), xoshiro256**
// (the high-volume generator), the seed derivation between them, the
// distributions and the saved form of each state; each subject is a header of
// its own under core/rng/, and including this one brings all of them.
//
// TWO MODES, ONE BODY (RNG-COMPILED-FN). The generator is compiled into the library and
// exported (GLINTFX_API), and every function also has an inline copy in these headers, under
// inline namespace rng_header_only. A program that links GlintFx (through CMake, which defines
// GLINTFX_RNG_COMPILED for the library and its consumers) calls the compiled functions. A program
// that only includes this header needs no link: it gets the inline copies, so a game can keep its
// rules free of the framework. Both modes give the same numbers and the same state, and they never
// collide in the linker. Proved by: rng_exports_test (the compiled functions, literal values),
// rng_standalone_test (the header-only mode, with no link), rng_mode_mix_test (both modes in one
// executable) and rng_export_symbols_test (the symbol table: every exported function, one by one).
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
// SAVED STATE. gltfx_pcg32_to_bytes, gltfx_splitmix64_to_bytes and
// gltfx_xoshiro256ss_to_bytes write each 64-bit word least significant byte
// first, in the order of the fields, on any machine; the matching from_bytes
// functions read them back. The PCG increment is written odd, as it acts.
// gltfx_xoshiro256ss_from_bytes returns no value for the all-zero state, which
// no seeding produces. The promise: the byte format, and the sequence drawn
// from a state, stay the same while the first number of the GlintFx version
// does not change; when it changes, the change log says whether an old save
// still works. Proved by: rng_standalone_test and rng_exports_test.
//
// SUPPORTED TARGETS. The promise that a seed gives the same numbers holds on the
// supported targets only, the systems listed under "Supported platforms" in the
// README, and all of them are 64-bit; nothing here promises a 32-bit target. The
// generators, the seed derivation and the integer draws use only the fixed-width
// types std::uint32_t and std::uint64_t, with no 128-bit type and no branch per
// compiler; in those parts, other integer types appear only as shift counts and
// loop indices (the saved state, under core/rng/, also uses bytes). The
// unit float and double take at most 24 or 53 bits and scale them by a power of
// two, and the Bernoulli draw compares that float with the probability. The
// fields in memory are in the host byte order; use the byte functions above, not
// a copy of the struct's memory, for a save that moves between machines.
// std::size_t, the index of the weighted draw, is 64 bits on every supported
// target, and the width of every draw comes from the VALUE of the bound, never
// from the size of a type.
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
// library may give different numbers from one implementation to another. EVERY
// one exists for BOTH generators, under the same name:
//
//   float, double in [0, 1)          gltfx_rng_f32_unit, gltfx_rng_f64_unit
//   integer below a bound            gltfx_rng_u32_below, gltfx_rng_u64_below
//   true with a probability          gltfx_rng_bernoulli
//   integer between two values       gltfx_rng_i32_between, gltfx_rng_i64_between
//   a list in random order           gltfx_rng_shuffle
//   an index chosen by weights       gltfx_rng_weighted_index
//
// Two lines cover the most common uses:
//
//     int die = glintfx::gltfx_rng_i32_between(gen, 1, 6);  // 1 to 6, both included
//     auto d100 = glintfx::gltfx_rng_weighted_index(gen);   // 00 to 99
//
// Both ends of "between" can come out unless gltfx_rng_bounds excludes one or
// both. An empty weight list stands for gltfx_rng_empty_list_size equal items,
// so a table that arrives empty from a file also draws 00 to 99: check it first
// (core/rng/weighted_index.hpp). An integer below a bound uses the nearly
// divisionless method of Lemire (https://arxiv.org/abs/1805.10941), with
// rejection, so it has no modulo bias. A unit float takes HIGH bits, so it is
// below 1. -ffast-math and its kin keep every promise here except those of the
// float weights. Proved by: rng_test, rng_cross_generator_test,
// rng_between_test, rng_shuffle_test and rng_weighted_index_test.
//
// OUTPUTS USED. How many generator outputs each function takes is part of the
// contract, frozen while the first number of the version does not change, so a
// saved state keeps reproducing the same sequence. "Guard" is whether an
// all-zero xoshiro256** state (a value-initialized struct) is first given the
// state the seeding rule gives four zero words.
//
//   function                     PCG32          xoshiro256**   guard
//   f32_unit                     1              1              no
//   f64_unit                     2              1              no
//   u32_below                    1 per try      1 per try      yes
//   u64_below                    2 per try      1 per try      yes
//   bernoulli                    1              1              no
//   i32_between                  as u32_below (whole range: 1) yes
//   i64_between                  as u64_below (whole range: 2 and 1)  yes
//   shuffle, n items             n - 1 draws below, none for 0 or 1
//   weighted_index, empty list   one u32_below(100)
//   weighted_index, integers     one draw below the total; none if refused
//   weighted_index, floats       one f64_unit; none if refused
//
// PRECONDITIONS. A bound of zero, a probability that is NaN or outside [0, 1],
// an empty interval and an unknown gltfx_rng_bounds value are caller errors. In
// a build of the caller without NDEBUG an assert() stops with a message that
// names the function. With NDEBUG the call is still total and defined, but the
// value is not a promise: 0 for a zero bound, false for NaN or a negative
// probability, true above 1, low for an empty interval, and an unknown bounds
// value counts as include_both. Proved by: rng_precondition_test.
//
// FORM. The structs are aggregates with public fields, so a saved state is
// copied field by field and a copy duplicates the state (that is the replay
// feature). Two states compare equal when they give the same sequence. The
// families do not convert into each other: a PCG32 state is never a
// xoshiro256** state. No function throws or allocates. Names in namespace
// glintfx::detail are not part of the public surface.
