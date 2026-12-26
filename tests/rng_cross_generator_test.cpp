// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>

#include <glintfx/core/rng.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "rng_draw_check.hpp"

// rng_cross_generator_test.cpp - RNG-DIST-COMPLETE: the unit draws, the draws below a bound and the
// Bernoulli draw on the generator that did not have them. Oracle hashes: rng_draw_check.hpp.

namespace {

using glintfx::gltfx_pcg32;
using glintfx::gltfx_xoshiro256ss;
using rng_test_support::check_draws;
using rng_test_support::pcg_42_54;
using rng_test_support::xoshiro_1234;
using rng_test_support::xoshiro_zero;

const gltfx_pcg32 k_pcg_after_8{0x0730f84eec16daf0ULL, 0x6dULL};
const gltfx_pcg32 k_pcg_after_16{0xbdaaa7a4f94ba8e8ULL, 0x6dULL};
const gltfx_xoshiro256ss k_x1234_after_8{
    {0xd058d4081b070347ULL, 0x60785010040e8140ULL, 0xe03808160b0380c3ULL, 0x30204e0f198301a1ULL}};

auto f32 = [](auto &gen) { return glintfx::gltfx_rng_f32_unit(gen); };
auto f64 = [](auto &gen) { return glintfx::gltfx_rng_f64_unit(gen); };

} // namespace

GLINTFX_TEST(f32_unit_on_both_generators) {
    const std::array<float, 8> pcg = {
        0x1.42b8040000000p-1f, 0x1.ed1fd00000000p-2f, 0x1.743a660000000p-1f, 0x1.07a5e40000000p-1f,
        0x1.7f48f00000000p-1f, 0x1.97dac00000000p-1f, 0x1.7f8d460000000p-1f, 0x1.025ffe0000000p-1f};
    check_draws(pcg_42_54(), f32, pcg, k_pcg_after_8);
    const std::array<float, 8> x = {0x0.0p+0f,
                                    0x0.0p+0f,
                                    0x0.0p+0f,
                                    0x1.0e00000000000p-4f,
                                    0x1.0e0b600000000p-4f,
                                    0x1.0e00400000000p-5f,
                                    0x1.c0e3860000000p-1f,
                                    0x1.d685a40000000p-2f};
    check_draws(xoshiro_1234(), f32, x, k_x1234_after_8);
    const std::array<float, 8> seeded = {
        0x1.5780b00000000p-4f, 0x1.8413640000000p-2f, 0x1.5c2ea60000000p-1f, 0x1.d9715a0000000p-1f,
        0x1.fbcdb80000000p-1f, 0x1.8a1b4a0000000p-1f, 0x1.7042a80000000p-1f, 0x1.b3344e0000000p-1f};
    check_draws(glintfx::gltfx_xoshiro256ss_seeded(42u), f32, seeded,
                gltfx_xoshiro256ss{{0x3ff3541a55275cb3ULL, 0x05b904af934edee8ULL,
                                    0x987e754d3544a2e8ULL, 0x9cecd5d01e182483ULL}});
}

GLINTFX_TEST(f64_unit_on_both_generators) {
    const std::array<double, 8> pcg = {
        0x1.42b8056ef68fep-1, 0x1.743a666107a5ep-1, 0x1.7f48f09797dacp-1, 0x1.7f8d475b025ffp-1,
        0x1.cc3e60b5f2709p-1, 0x1.96dc37f0ee018p-3, 0x1.daf0d04c70448p-1, 0x1.5d089eb8e2dc0p-3};
    check_draws(pcg_42_54(), f64, pcg, k_pcg_after_16);
    const std::array<double, 8> x = {0x1.4000000000000p-51, 0x0.0p+0,
                                     0x1.6801c00000000p-34, 0x1.0e00000000098p-4,
                                     0x1.0e0b61ce10098p-4,  0x1.0e00439c28750p-5,
                                     0x1.c0e38785c287ep-1,  0x1.d685a43bde880p-2};
    check_draws(xoshiro_1234(), f64, x, k_x1234_after_8);
}

// Two values worked out by hand: the published PCG round one, joined high word first, and the
// first xoshiro256** output of seed 42 (rng_exports_test).
GLINTFX_TEST(unit_values_worked_out_by_hand) {
    gltfx_pcg32 pcg = pcg_42_54();
    const std::uint64_t joined = (std::uint64_t{0xa15c02b7u} << 32u) | 0x7b47f409u;
    GLINTFX_CHECK_EQ(glintfx::gltfx_rng_f64_unit(pcg),
                     static_cast<double>(joined >> 11u) * 0x1.0p-53);
    gltfx_xoshiro256ss x = glintfx::gltfx_xoshiro256ss_seeded(42u);
    GLINTFX_CHECK_EQ(glintfx::gltfx_rng_f32_unit(x),
                     static_cast<float>(1546998764402558742ULL >> 40u) * 0x1.0p-24F);
}

// A unit draw never applies the all-zero guard: the all-zero state stays and gives 0.
GLINTFX_TEST(unit_draws_leave_the_all_zero_xoshiro_alone) {
    gltfx_xoshiro256ss gen = xoshiro_zero();
    GLINTFX_CHECK_EQ(glintfx::gltfx_rng_f32_unit(gen), 0.0F);
    GLINTFX_CHECK_EQ(glintfx::gltfx_rng_f64_unit(gen), 0.0);
    GLINTFX_CHECK(gen == xoshiro_zero());
}

GLINTFX_TEST(u32_below_on_xoshiro) {
    const auto below = [](std::uint32_t bound) {
        return
            [bound](gltfx_xoshiro256ss &gen) { return glintfx::gltfx_rng_u32_below(gen, bound); };
    };
    const gltfx_xoshiro256ss after{{0x1c7242088587c2ccULL, 0x2800c80800c16017ULL,
                                    0x4c6c5a1a050962f1ULL, 0x9403ef8ec5c35298ULL}};
    check_draws(xoshiro_1234(), below(6u), std::array<std::uint32_t, 8>{0, 0, 0, 5, 2, 3, 0, 4},
                after);
    check_draws(xoshiro_1234(), below(100u),
                std::array<std::uint32_t, 8>{6, 6, 3, 87, 45, 57, 15, 78}, after);
    check_draws(xoshiro_1234(), below(2147483649u),
                std::array<std::uint32_t, 8>{1882776033u, 1684776064u, 1924195958u, 1807261244u,
                                             475834521u, 1350577123u, 454806900u, 1594080905u},
                gltfx_xoshiro256ss{{0xc7ad2aaaa495543dULL, 0xaedeb7a6dfa63af5ULL,
                                    0xe80d1608e0b82eb2ULL, 0xb4389ad8dc2e43bcULL}});
}

// The guard comes first, so the all-zero state does not loop on a rejecting bound.
GLINTFX_TEST(u32_below_guards_the_all_zero_xoshiro) {
    const auto below = [](std::uint32_t bound) {
        return
            [bound](gltfx_xoshiro256ss &gen) { return glintfx::gltfx_rng_u32_below(gen, bound); };
    };
    const gltfx_xoshiro256ss after{{0x0818000000606085ULL, 0x0408230080208001ULL,
                                    0x0a1d02048022c080ULL, 0x0400a0038060a088ULL}};
    check_draws(xoshiro_zero(), below(6u), std::array<std::uint32_t, 8>{0, 0, 0, 2, 2, 0, 0, 2},
                after);
    check_draws(xoshiro_zero(), below(100u),
                std::array<std::uint32_t, 8>{1, 1, 0, 40, 40, 11, 6, 47}, after);
}

GLINTFX_TEST(u64_below_on_pcg) {
    const auto below = [](std::uint64_t bound) {
        return [bound](gltfx_pcg32 &gen) { return glintfx::gltfx_rng_u64_below(gen, bound); };
    };
    check_draws(pcg_42_54(), below(6u), std::array<std::uint64_t, 8>{3, 4, 4, 4, 5, 1, 5, 1},
                k_pcg_after_16);
    check_draws(pcg_42_54(), below(9223372036854775809ULL),
                std::array<std::uint64_t, 8>{6904647312181997623ULL, 8291012760143930824ULL,
                                             1832335573887490812ULL, 1571907914747986117ULL,
                                             7452112995609509635ULL, 2590854327311890764ULL,
                                             3430454091119133334ULL, 3947348991345232516ULL},
                gltfx_pcg32{0x666bfacacaacb42eULL, 0x6dULL});
}

GLINTFX_TEST(bernoulli_on_xoshiro) {
    const auto chance = [](float p) {
        return [p](gltfx_xoshiro256ss &gen) { return glintfx::gltfx_rng_bernoulli(gen, p); };
    };
    check_draws(xoshiro_1234(), chance(0.0F),
                std::array<bool, 8>{false, false, false, false, false, false, false, false},
                k_x1234_after_8);
    check_draws(xoshiro_1234(), chance(0.25F),
                std::array<bool, 8>{true, true, true, true, true, true, false, false},
                k_x1234_after_8);
    check_draws(xoshiro_1234(), chance(0.5F),
                std::array<bool, 8>{true, true, true, true, true, true, false, true},
                k_x1234_after_8);
    check_draws(xoshiro_1234(), chance(1.0F),
                std::array<bool, 8>{true, true, true, true, true, true, true, true},
                k_x1234_after_8);
}
