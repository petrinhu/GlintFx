// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include <glintfx/core/rng.hpp>

// core/rng/xoshiro_state.hpp - RNG-XOSHIRO (D-RNG-4 of the plan), internal: NOT
// under include/, not frozen ABI, no GLINTFX_API. It is the one place where the
// four words of a xoshiro256** state are put together, and it enforces the rule
// that the all-zero state is never handed out. The public seeder composes
// SplitMix64 with this atom; the guard is tested directly in rng_atoms_test,
// because SplitMix64 is a bijection of its counter and the public path can
// never produce four zero words.

namespace glintfx {

// Builds a state from four words in the order w0..w3. If all four are zero, the
// last word is forced to 1: the all-zero state would make xoshiro256** return
// zeros forever. Otherwise the words are kept exactly as given. Total: no input
// makes it fail.
[[nodiscard]] gltfx_xoshiro256ss xoshiro_state_from_words(std::uint64_t w0, std::uint64_t w1,
                                                          std::uint64_t w2,
                                                          std::uint64_t w3) noexcept;

} // namespace glintfx
