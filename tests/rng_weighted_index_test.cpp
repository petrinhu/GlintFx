// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>

#include <glintfx/core/rng.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "rng_draw_check.hpp"

// rng_weighted_index_test.cpp - RNG-DIST-COMPLETE: the index chosen by weights. Oracle hashes:
// rng_draw_check.hpp.

namespace {

using glintfx::gltfx_pcg32;
using glintfx::gltfx_xoshiro256ss;
using rng_test_support::check_draws;
using rng_test_support::pcg_42_54;
using rng_test_support::xoshiro_1234;
using rng_test_support::xoshiro_zero;

static_assert(glintfx::gltfx_rng_empty_list_size == 100u);

using u32_list = std::vector<std::uint32_t>;
using f32_list = std::vector<float>;
using eight = std::array<std::size_t, 8>;

const gltfx_pcg32 k_pcg_after_8{0x0730f84eec16daf0ULL, 0x6dULL};
const gltfx_pcg32 k_pcg_after_16{0xbdaaa7a4f94ba8e8ULL, 0x6dULL};
const gltfx_xoshiro256ss k_x1234_small{
    {0x1c7242088587c2ccULL, 0x2800c80800c16017ULL, 0x4c6c5a1a050962f1ULL, 0x9403ef8ec5c35298ULL}};
const gltfx_xoshiro256ss k_x1234_after_8{
    {0xd058d4081b070347ULL, 0x60785010040e8140ULL, 0xe03808160b0380c3ULL, 0x30204e0f198301a1ULL}};
const gltfx_xoshiro256ss k_zero_after_8{
    {0x0818000000606085ULL, 0x0408230080208001ULL, 0x0a1d02048022c080ULL, 0x0400a0038060a088ULL}};

// The index, or a value no list can give when the draw answers "no value".
template <typename Gen, typename Weight>
std::size_t index_of(Gen &gen, const std::vector<Weight> &weights) {
    return glintfx::gltfx_rng_weighted_index(gen, std::span<const Weight>(weights))
        .value_or(static_cast<std::size_t>(-1));
}

auto pick(const u32_list &weights) {
    return [weights](auto &gen) { return index_of(gen, weights); };
}

auto pick(const f32_list &weights) {
    return [weights](auto &gen) { return index_of(gen, weights); };
}

} // namespace

GLINTFX_TEST(integer_weights_follow_the_oracle) {
    check_draws(pcg_42_54(), pick(u32_list{1, 0, 3, 6}), eight{3, 3, 3, 3, 3, 3, 3, 3},
                k_pcg_after_8);
    check_draws(pcg_42_54(), pick(u32_list{1, 0, 3, 6}),
                std::array<std::size_t, 32>{3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 3, 2, 2, 2,
                                            3, 3, 3, 3, 3, 2, 2, 2, 3, 3, 2, 3, 2, 2, 3, 2},
                gltfx_pcg32{0x51f32bf17a9ca9d8ULL, 0x6dULL});
    check_draws(xoshiro_1234(), pick(u32_list{1, 0, 3, 6}), eight{0, 0, 0, 3, 3, 3, 2, 3},
                k_x1234_small);
    check_draws(xoshiro_1234(), pick(u32_list{1, 0, 3, 6}),
                std::array<std::size_t, 32>{0, 0, 0, 3, 3, 3, 2, 3, 0, 3, 3, 3, 3, 0, 2, 0,
                                            3, 3, 3, 3, 2, 3, 0, 3, 3, 3, 3, 3, 0, 3, 3, 2},
                gltfx_xoshiro256ss{{0x2c117494e8875231ULL, 0x7ccdc5e7af70a625ULL,
                                    0x9428db5dc7be70f7ULL, 0x91d2689657e128e6ULL}});
    check_draws(xoshiro_zero(), pick(u32_list{1, 0, 3, 6}), eight{0, 0, 0, 3, 3, 2, 0, 3},
                k_zero_after_8);
    check_draws(pcg_42_54(), pick(u32_list{0, 0, 5, 0}), eight{2, 2, 2, 2, 2, 2, 2, 2},
                k_pcg_after_8);
    check_draws(xoshiro_1234(), pick(u32_list{0, 0, 5, 0}), eight{2, 2, 2, 2, 2, 2, 2, 2},
                k_x1234_small);
}

// A total above 32 bits takes the 64-bit draw.
GLINTFX_TEST(a_total_above_32_bits_takes_the_wide_draw) {
    const u32_list big = {0xffffffffu, 0xffffffffu};
    check_draws(pcg_42_54(), pick(big), eight{1, 1, 1, 1, 1, 0, 1, 0}, k_pcg_after_16);
    check_draws(xoshiro_1234(), pick(big), eight{0, 0, 0, 0, 0, 1, 0, 1},
                gltfx_xoshiro256ss{{0x8000ca17068a83a6ULL, 0x50188c0e140a02c4ULL,
                                    0x9040d40312848384ULL, 0xb01c2a0b03c3e3b1ULL}});
    check_draws(xoshiro_zero(), pick(big), eight{0, 0, 0, 0, 0, 0, 0, 0},
                gltfx_xoshiro256ss{{0x0804030504204080ULL, 0x481c230481004081ULL,
                                    0x4410030105008000ULL, 0x4800200185406084ULL}});
}

GLINTFX_TEST(float_weights_follow_the_oracle) {
    check_draws(pcg_42_54(), pick(f32_list{0.5F, 0.0F, 1.5F, 3.0F}), eight{3, 3, 3, 3, 3, 2, 3, 2},
                k_pcg_after_16);
    check_draws(pcg_42_54(), pick(f32_list{0.25F, 0.5F, 1.5F, 3.0F}), eight{3, 3, 3, 3, 3, 2, 3, 2},
                k_pcg_after_16);
    check_draws(pcg_42_54(), pick(f32_list{0.0F, 0.0F, 0.25F, 0.0F}), eight{2, 2, 2, 2, 2, 2, 2, 2},
                k_pcg_after_16);
    check_draws(xoshiro_1234(), pick(f32_list{0.5F, 0.0F, 1.5F, 3.0F}),
                eight{0, 0, 0, 0, 0, 0, 3, 3}, k_x1234_after_8);
    check_draws(xoshiro_1234(), pick(f32_list{0.25F, 0.5F, 1.5F, 3.0F}),
                eight{0, 0, 0, 1, 1, 0, 3, 3}, k_x1234_after_8);
    check_draws(xoshiro_zero(), pick(f32_list{0.0F, 0.0F, 0.25F, 0.0F}),
                eight{2, 2, 2, 2, 2, 2, 2, 2}, xoshiro_zero());
    // A negative zero counts as zero.
    check_draws(pcg_42_54(), pick(f32_list{-0.0F, 0.0F, 0.25F, -0.0F}),
                eight{2, 2, 2, 2, 2, 2, 2, 2}, k_pcg_after_16);
}

GLINTFX_TEST(refused_weights_answer_no_value_and_draw_nothing) {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    const std::array<f32_list, 5> refused = {f32_list{0.0F, 0.0F}, f32_list{1.0F, nan},
                                             f32_list{1.0F, -1.0F}, f32_list{1.0F, inf},
                                             f32_list{-0.0F}};
    gltfx_pcg32 pcg = pcg_42_54();
    gltfx_xoshiro256ss zero = xoshiro_zero();
    for (const f32_list &weights : refused) {
        const std::span<const float> view(weights);
        GLINTFX_CHECK(!glintfx::gltfx_rng_weighted_index(pcg, view).has_value());
        GLINTFX_CHECK(!glintfx::gltfx_rng_weighted_index(zero, view).has_value());
    }
    const u32_list zeros = {0, 0, 0};
    const std::span<const std::uint32_t> view(zeros);
    GLINTFX_CHECK(!glintfx::gltfx_rng_weighted_index(pcg, view).has_value());
    GLINTFX_CHECK(!glintfx::gltfx_rng_weighted_index(zero, view).has_value());
    GLINTFX_CHECK(pcg == pcg_42_54());
    GLINTFX_CHECK(zero == xoshiro_zero());
}

GLINTFX_TEST(a_zero_weight_never_comes_out) {
    const u32_list integers = {1, 0, 3, 6};
    const f32_list floats = {0.5F, 0.0F, 1.5F, 3.0F};
    gltfx_pcg32 pcg = pcg_42_54();
    gltfx_xoshiro256ss x = xoshiro_1234();
    int zero_picked = 0;
    for (int i = 0; i < 10000; ++i) {
        zero_picked += index_of(pcg, integers) == 1u ? 1 : 0;
        zero_picked += index_of(x, floats) == 1u ? 1 : 0;
    }
    GLINTFX_CHECK_EQ(zero_picked, 0);
}

// No list, an empty integer list and an empty float list all draw like a hundred equal weights.
GLINTFX_TEST(an_empty_list_draws_from_00_to_99) {
    const eight expected = {63, 48, 72, 51, 74, 79, 74, 50};
    check_draws(
        pcg_42_54(),
        [](gltfx_pcg32 &gen) { return glintfx::gltfx_rng_weighted_index(gen).value_or(999); },
        expected, k_pcg_after_8);
    check_draws(pcg_42_54(), pick(u32_list{}), expected, k_pcg_after_8);
    check_draws(pcg_42_54(), pick(f32_list{}), expected, k_pcg_after_8);
    check_draws(pcg_42_54(), pick(u32_list(100, 1u)), expected, k_pcg_after_8);
    check_draws(
        pcg_42_54(),
        [](gltfx_pcg32 &gen) { return std::size_t{glintfx::gltfx_rng_u32_below(gen, 100u)}; },
        expected, k_pcg_after_8);
    const eight x = {6, 6, 3, 87, 45, 57, 15, 78};
    check_draws(xoshiro_1234(), pick(u32_list{}), x, k_x1234_small);
    check_draws(xoshiro_1234(), pick(f32_list{}), x, k_x1234_small);
    check_draws(xoshiro_1234(), pick(u32_list(100, 1u)), x, k_x1234_small);
    const eight zero = {1, 1, 0, 40, 40, 11, 6, 47};
    check_draws(xoshiro_zero(), pick(u32_list{}), zero, k_zero_after_8);
    check_draws(xoshiro_zero(), pick(f32_list{}), zero, k_zero_after_8);
}

GLINTFX_TEST(an_empty_list_reaches_00_and_99) {
    gltfx_pcg32 gen = pcg_42_54();
    std::size_t lowest = 999;
    std::size_t highest = 0;
    for (int i = 0; i < 10000; ++i) {
        const std::size_t value = glintfx::gltfx_rng_weighted_index(gen).value_or(999);
        lowest = value < lowest ? value : lowest;
        highest = value > highest ? value : highest;
    }
    GLINTFX_CHECK_EQ(lowest, 0u);
    GLINTFX_CHECK_EQ(highest, 99u);
}
