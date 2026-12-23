// SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/rng.hpp>

#include "core/rng/xoshiro_state.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// rng_atoms_test.cpp - RNG-XOSHIRO (TODO.md W9-D, GL-20/GL-40): the internal
// atom of the xoshiro256** seeding, xoshiro_state_from_words (D-RNG-4 of the
// plan). It is not exported (no GLINTFX_API), so on the shared Windows build it
// does not leave the DLL; this test recompiles the atom straight into its own
// executable, the same technique as atlas_geometry_test. The guard never fires
// through the public seeder (SplitMix64 is a bijection of its state), so the
// guard is proved here, directly, with the four zero words that the public path
// can never produce.

GLINTFX_TEST(xoshiro_state_guard_forces_nonzero_when_all_four_words_are_zero) {
    const glintfx::gltfx_xoshiro256ss gen = glintfx::xoshiro_state_from_words(0u, 0u, 0u, 0u);
    // The guard forces the last word to 1 and leaves the other three at zero.
    const std::array<std::uint64_t, 4> expected = {0u, 0u, 0u, 1u};
    std::size_t checked = 0;
    for (std::size_t w = 0; w < expected.size(); ++w) {
        GLINTFX_CHECK_EQ(gen.words[w], expected[w]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 4u);
    // The state that comes out is not all zero, so it is a legal xoshiro256**
    // state.
    GLINTFX_CHECK(gen.words[0] != 0u || gen.words[1] != 0u || gen.words[2] != 0u ||
                  gen.words[3] != 0u);
}

GLINTFX_TEST(xoshiro_state_keeps_nonzero_words_in_their_order) {
    // A guard that fired on every input, or a constructor that reordered the
    // words, would fail here: the four words must come out exactly in the order
    // they went in.
    const glintfx::gltfx_xoshiro256ss gen = glintfx::xoshiro_state_from_words(1u, 2u, 3u, 4u);
    const std::array<std::uint64_t, 4> expected = {1u, 2u, 3u, 4u};
    std::size_t checked = 0;
    for (std::size_t w = 0; w < expected.size(); ++w) {
        GLINTFX_CHECK_EQ(gen.words[w], expected[w]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 4u);
}

GLINTFX_TEST(xoshiro_state_guard_does_not_fire_when_one_word_is_nonzero) {
    // Only the all-zero input triggers the guard: a single non-zero word leaves
    // the state untouched.
    const glintfx::gltfx_xoshiro256ss gen = glintfx::xoshiro_state_from_words(0u, 0u, 0u, 5u);
    const std::array<std::uint64_t, 4> expected = {0u, 0u, 0u, 5u};
    std::size_t checked = 0;
    for (std::size_t w = 0; w < expected.size(); ++w) {
        GLINTFX_CHECK_EQ(gen.words[w], expected[w]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 4u);
}
