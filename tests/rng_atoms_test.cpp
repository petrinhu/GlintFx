// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/rng.hpp>
#include <glintfx/core/rng/impl/interval.hpp>
#include <glintfx/core/rng/impl/mul_hi64.hpp>
#include <glintfx/core/rng/impl/unit_from_bits.hpp>
#include <glintfx/core/rng/impl/weight_sum.hpp>
#include <glintfx/core/rng/impl/words.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// rng_atoms_test.cpp - RNG-XOSHIRO (TODO.md W9-D, GL-20/GL-40): the atoms of the generators, in
// namespace glintfx::detail, tested directly. The guard of xoshiro_state_from_words (D-RNG-4)
// never fires through the public seeder (SplitMix64 is a bijection of its state), so it is proved
// here with the four zero words that the public path can never produce.

GLINTFX_TEST(xoshiro_state_guard_forces_nonzero_when_all_four_words_are_zero) {
    const glintfx::gltfx_xoshiro256ss gen =
        glintfx::detail::xoshiro_state_from_words(0u, 0u, 0u, 0u);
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
    const glintfx::gltfx_xoshiro256ss gen =
        glintfx::detail::xoshiro_state_from_words(1u, 2u, 3u, 4u);
    const std::array<std::uint64_t, 4> expected = {1u, 2u, 3u, 4u};
    std::size_t checked = 0;
    for (std::size_t w = 0; w < expected.size(); ++w) {
        GLINTFX_CHECK_EQ(gen.words[w], expected[w]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 4u);
}

// D-RNG-3 (RNG-DIST): the high half of a 64x64 product. The extremes and the zero cases by hand
// arithmetic, the four other pairs from the independent oracle (oraculo.py, sha256
// c13673819fef8e39a7a2bc7a6776896a3d16dcb463310eabcddd7ece328f327d).
GLINTFX_TEST(mul_hi64_returns_the_high_half_of_the_product) {
    struct product_case {
        std::uint64_t a;
        std::uint64_t b;
        std::uint64_t high;
    };
    constexpr std::array<product_case, 8> k_cases = {{
        {0xffffffffffffffffULL, 0xffffffffffffffffULL, 0xfffffffffffffffeULL},
        {0x0000000100000000ULL, 0x0000000100000000ULL, 1ULL},
        {0ULL, 0xffffffffffffffffULL, 0ULL},
        {1ULL, 0xffffffffffffffffULL, 0ULL},
        {0x0000000000002d00ULL, 0ULL, 0ULL},
        {0x000000005a007080ULL, 0x10e0000000009d80ULL, 0x0000000005eec76aULL},
        {0x10e0b61ce1009d80ULL, 0x0870021ce143ad00ULL, 0x008e68243c849062ULL},
        {0xe071c3c2e143f089ULL, 0x75a1690ef7a20380ULL, 0x6721821ff7232aa6ULL},
    }};
    std::size_t checked = 0;
    for (const product_case &c : k_cases) {
        GLINTFX_CHECK_EQ(glintfx::detail::mul_hi64(c.a, c.b), c.high);
        GLINTFX_CHECK_EQ(glintfx::detail::mul_hi64(c.b, c.a), c.high);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_cases.size());
}

// F1 (D-RNG-5): the largest input gives the largest value below 1, never 1.0; only the high
// bits count.
GLINTFX_TEST(unit_f32_from_bits_takes_the_24_high_bits) {
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f32_from_bits(0xffffffffu), 1.0F - 0x1.0p-24F);
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f32_from_bits(0x80000000u), 0.5F);
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f32_from_bits(0x000000ffu), 0.0F);
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f32_from_bits(0x00000100u), 0x1.0p-24F);
}

GLINTFX_TEST(unit_f64_from_bits_takes_the_53_high_bits) {
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f64_from_bits(0xffffffffffffffffULL), 1.0 - 0x1.0p-53);
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f64_from_bits(0x8000000000000000ULL), 0.5);
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f64_from_bits(0x7ffULL), 0.0);
    GLINTFX_CHECK_EQ(glintfx::detail::unit_f64_from_bits(0x800ULL), 0x1.0p-53);
}

GLINTFX_TEST(xoshiro_state_guard_does_not_fire_when_one_word_is_nonzero) {
    // Only the all-zero input triggers the guard: a single non-zero word leaves
    // the state untouched.
    const glintfx::gltfx_xoshiro256ss gen =
        glintfx::detail::xoshiro_state_from_words(0u, 0u, 0u, 5u);
    const std::array<std::uint64_t, 4> expected = {0u, 0u, 0u, 5u};
    std::size_t checked = 0;
    for (std::size_t w = 0; w < expected.size(); ++w) {
        GLINTFX_CHECK_EQ(gen.words[w], expected[w]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 4u);
}

// RNG-DIST-COMPLETE: the two halves of a 64-bit word, the first argument being the high one.
GLINTFX_TEST(words_split_and_join_high_first) {
    GLINTFX_CHECK_EQ(glintfx::detail::high_word(0xa15c02b77b47f409ULL), 0xa15c02b7u);
    GLINTFX_CHECK_EQ(glintfx::detail::join_words(0xa15c02b7u, 0x7b47f409u), 0xa15c02b77b47f409ULL);
    GLINTFX_CHECK_EQ(glintfx::detail::join_words(0u, 0xffffffffu), 0xffffffffULL);
}

// The integer weights are summed in 64 bits; up to 2^32 items the sum cannot overflow.
GLINTFX_TEST(weights_are_summed_and_the_item_ceiling_is_2_to_the_32) {
    const std::array<std::uint32_t, 3> big = {0xffffffffu, 0xffffffffu, 2u};
    GLINTFX_CHECK_EQ(glintfx::detail::weights_total(std::span<const std::uint32_t>(big)),
                     0x200000000ULL);
    const std::array<float, 3> floats = {0.5F, 1.5F, 0.25F};
    const auto total = glintfx::detail::weights_total(std::span<const float>(floats));
    GLINTFX_CHECK(total.has_value() && *total == 2.25);
    const std::array<float, 2> negative = {1.0F, -1.0F};
    GLINTFX_CHECK(!glintfx::detail::weights_total(std::span<const float>(negative)).has_value());
    GLINTFX_CHECK(glintfx::detail::weight_count_can_be_summed(0x100000000ULL));
    GLINTFX_CHECK(!glintfx::detail::weight_count_can_be_summed(0x100000001ULL));
}
