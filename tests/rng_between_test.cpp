// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <limits>

#include <glintfx/core/rng.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "rng_draw_check.hpp"

// rng_between_test.cpp - RNG-DIST-COMPLETE: the integer between two values, both widths, both
// generators, the four choices of ends. Oracle hashes: rng_draw_check.hpp. Two values come from
// published vectors and need no oracle: the whole range returns the raw word.

namespace {

using glintfx::gltfx_pcg32;
using glintfx::gltfx_rng_bounds;
using glintfx::gltfx_xoshiro256ss;
using rng_test_support::check_draws;
using rng_test_support::pcg_42_54;
using rng_test_support::xoshiro_1234;
using rng_test_support::xoshiro_zero;

static_assert(static_cast<int>(gltfx_rng_bounds::include_both) == 0);
static_assert(static_cast<int>(gltfx_rng_bounds::exclude_high) == 1);
static_assert(static_cast<int>(gltfx_rng_bounds::exclude_low) == 2);
static_assert(static_cast<int>(gltfx_rng_bounds::exclude_both) == 3);

constexpr std::int32_t k_min32 = std::numeric_limits<std::int32_t>::min();
constexpr std::int32_t k_max32 = std::numeric_limits<std::int32_t>::max();
constexpr std::int64_t k_min64 = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t k_max64 = std::numeric_limits<std::int64_t>::max();

const gltfx_pcg32 k_pcg_after_8{0x0730f84eec16daf0ULL, 0x6dULL};
const gltfx_pcg32 k_pcg_after_16{0xbdaaa7a4f94ba8e8ULL, 0x6dULL};
const gltfx_xoshiro256ss k_x1234_small{
    {0x1c7242088587c2ccULL, 0x2800c80800c16017ULL, 0x4c6c5a1a050962f1ULL, 0x9403ef8ec5c35298ULL}};
const gltfx_xoshiro256ss k_x1234_after_8{
    {0xd058d4081b070347ULL, 0x60785010040e8140ULL, 0xe03808160b0380c3ULL, 0x30204e0f198301a1ULL}};
const gltfx_xoshiro256ss k_x1234_wide{
    {0x8000ca17068a83a6ULL, 0x50188c0e140a02c4ULL, 0x9040d40312848384ULL, 0xb01c2a0b03c3e3b1ULL}};
const gltfx_xoshiro256ss k_x1234_one_draw{{7u, 0u, 0x40002u, 0x0000c00000000000ULL}};
const gltfx_xoshiro256ss k_zero_one_draw{{1u, 0u, 0u, 0x0000200000000000ULL}};

auto i32_of(std::int32_t low, std::int32_t high,
            gltfx_rng_bounds bounds = gltfx_rng_bounds::include_both) {
    return [=](auto &gen) { return glintfx::gltfx_rng_i32_between(gen, low, high, bounds); };
}

auto i64_of(std::int64_t low, std::int64_t high,
            gltfx_rng_bounds bounds = gltfx_rng_bounds::include_both) {
    return [=](auto &gen) { return glintfx::gltfx_rng_i64_between(gen, low, high, bounds); };
}

} // namespace

GLINTFX_TEST(i32_between_pcg_includes_both_ends_by_default) {
    check_draws(pcg_42_54(), i32_of(1, 6), std::array<std::int32_t, 8>{4, 3, 5, 4, 5, 5, 5, 4},
                k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(-5, 5), std::array<std::int32_t, 8>{1, 0, 2, 0, 3, 3, 3, 0},
                k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(-2000000000, 2000000000),
                std::array<std::int32_t, 8>{521240882, -73733321, 908032224, 59750217, 994413446,
                                            1186363323, 18554551, 1595653618},
                gltfx_pcg32{0x91723b7b84518c9dULL, 0x6dULL});
    // The whole range returns the raw word; the first is the published 0xa15c02b7.
    check_draws(pcg_42_54(), i32_of(k_min32, k_max32),
                std::array<std::int32_t, 8>{static_cast<std::int32_t>(0xa15c02b7u), 2068313097,
                                            -1172491472, -2083327341, -1079740341, -873635730,
                                            -1077501011, -2127560851},
                k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(k_max32 - 1, k_max32),
                std::array<std::int32_t, 8>{k_max32, k_max32 - 1, k_max32, k_max32, k_max32,
                                            k_max32, k_max32, k_max32},
                k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(k_min32, k_min32 + 1),
                std::array<std::int32_t, 8>{k_min32 + 1, k_min32, k_min32 + 1, k_min32 + 1,
                                            k_min32 + 1, k_min32 + 1, k_min32 + 1, k_min32 + 1},
                k_pcg_after_8);
}

GLINTFX_TEST(i32_between_xoshiro_includes_both_ends_by_default) {
    check_draws(xoshiro_1234(), i32_of(1, 6), std::array<std::int32_t, 8>{1, 1, 1, 6, 3, 4, 1, 5},
                k_x1234_small);
    check_draws(xoshiro_1234(), i32_of(-5, 5),
                std::array<std::int32_t, 8>{-5, -5, -5, 4, 0, 1, -4, 3}, k_x1234_small);
    check_draws(xoshiro_1234(), i32_of(-2000000000, 2000000000),
                std::array<std::int32_t, 8>{-1736284707, -1868163560, 1506943645, -162023293,
                                            297449197, -1370163737, 1138139963, -1725298867},
                gltfx_xoshiro256ss{{0xa071658e4085f043ULL, 0x781ed01a804fc02aULL,
                                    0xc00e199040a0a03dULL, 0x4651f78064f0d8a0ULL}});
    check_draws(xoshiro_1234(), i32_of(k_min32, k_max32),
                std::array<std::int32_t, 8>{0, 0, 0, 283115520, 283162140, 141558300, -529415230,
                                            1973512462},
                k_x1234_after_8);
    check_draws(xoshiro_1234(), i32_of(k_max32 - 1, k_max32),
                std::array<std::int32_t, 8>{k_max32 - 1, k_max32 - 1, k_max32 - 1, k_max32 - 1,
                                            k_max32 - 1, k_max32 - 1, k_max32, k_max32 - 1},
                k_x1234_after_8);
    check_draws(xoshiro_zero(), i32_of(1, 6), std::array<std::int32_t, 8>{1, 1, 1, 3, 3, 1, 1, 3},
                gltfx_xoshiro256ss{{0x0818000000606085ULL, 0x0408230080208001ULL,
                                    0x0a1d02048022c080ULL, 0x0400a0038060a088ULL}});
    check_draws(
        xoshiro_zero(), i32_of(k_min32, k_max32),
        std::array<std::int32_t, 8>{0, 0, 0, 47185920, 47186010, 90, 1756650074, 1756661526},
        gltfx_xoshiro256ss{{0x081020020400c081ULL, 0x5018080601024000ULL, 0x0004020400004000ULL,
                            0x5000010205008000ULL}});
}

GLINTFX_TEST(i64_between_pcg_includes_both_ends_by_default) {
    check_draws(pcg_42_54(), i64_of(1, 6), std::array<std::int64_t, 8>{4, 5, 5, 5, 6, 2, 6, 2},
                k_pcg_after_16);
    check_draws(pcg_42_54(), i64_of(-5, 5), std::array<std::int64_t, 8>{1, 2, 3, 3, 4, -3, 5, -4},
                k_pcg_after_16);
    check_draws(pcg_42_54(), i64_of(-6000000000000000000LL, 6000000000000000000LL),
                std::array<std::int64_t, 8>{1563722646278049805LL, 2724096672185522190LL,
                                            2983240339336704921LL, 5131422149630094484LL,
                                            -3954880828659689228LL, 1603195249621637600LL,
                                            3695516519336748855LL, -2629188131681973418LL},
                gltfx_pcg32{0x20f44960ce264de0ULL, 0x6dULL});
    check_draws(pcg_42_54(), i64_of(k_min64, k_max64),
                std::array<std::int64_t, 8>{-6819572748675189751LL, -5035812524867259757LL,
                                            -4637449449345556370LL, -4627831601484529811LL,
                                            -1864718553421689968LL, 3664671147774981625LL,
                                            -1335202776155536355LL, 3143815829495972235LL},
                k_pcg_after_16);
    check_draws(pcg_42_54(), i64_of(k_max64 - 1, k_max64),
                std::array<std::int64_t, 8>{k_max64, k_max64, k_max64, k_max64, k_max64,
                                            k_max64 - 1, k_max64, k_max64 - 1},
                k_pcg_after_16);
    check_draws(pcg_42_54(), i64_of(k_min64, k_min64 + 1),
                std::array<std::int64_t, 8>{k_min64 + 1, k_min64 + 1, k_min64 + 1, k_min64 + 1,
                                            k_min64 + 1, k_min64, k_min64 + 1, k_min64},
                k_pcg_after_16);
}

GLINTFX_TEST(i64_between_xoshiro_includes_both_ends_by_default) {
    check_draws(xoshiro_1234(), i64_of(1, 6), std::array<std::int64_t, 8>{1, 1, 1, 1, 1, 6, 3, 4},
                k_x1234_wide);
    check_draws(xoshiro_1234(), i64_of(-5, 5),
                std::array<std::int64_t, 8>{-5, -5, -5, -5, -5, 4, 0, 1}, k_x1234_wide);
    check_draws(xoshiro_1234(), i64_of(-6000000000000000000LL, 6000000000000000000LL),
                std::array<std::int64_t, 8>{-5999999999017726988LL, -5208854117769052356LL,
                                            -5604490676298908237LL, 4520830937325794974LL,
                                            -486069875860635520LL, -4110491208136484299LL,
                                            4752282804570425482LL, -3341067407763974623LL},
                gltfx_xoshiro256ss{{0xe8c9abb8e29616d4ULL, 0xdaeef053b448d8b4ULL,
                                    0xcc9a22b7b6128fe5ULL, 0x08df2ec73ba4f97eULL}});
    // The whole range returns the raw word; the first is the published 11520.
    check_draws(xoshiro_1234(), i64_of(k_min64, k_max64),
                std::array<std::int64_t, 8>{11520, 0, 1509978240, 1215971899390074240LL,
                                            1216172134540287360LL, 607988272756665600LL,
                                            -2273821095074991991LL, 8476171486693032832LL},
                k_x1234_after_8);
    check_draws(xoshiro_zero(), i64_of(1, 6), std::array<std::int64_t, 8>{1, 1, 1, 1, 3, 3, 1, 1},
                gltfx_xoshiro256ss{{0x0804030504204080ULL, 0x481c230481004081ULL,
                                    0x4410030105008000ULL, 0x4800200185406084ULL}});
    check_draws(xoshiro_zero(), i64_of(k_min64, k_max64),
                std::array<std::int64_t, 8>{0, 0, 5760, 202661983231678080LL, 202662370533709440LL,
                                            387302768928LL, 7544754619101697952LL,
                                            7544803807213912352LL},
                gltfx_xoshiro256ss{{0x081020020400c081ULL, 0x5018080601024000ULL,
                                    0x0004020400004000ULL, 0x5000010205008000ULL}});
}

// low == high returns low and still consumes the draws of the general rule.
GLINTFX_TEST(between_with_equal_ends_returns_it_and_draws_once) {
    check_draws(pcg_42_54(), i32_of(7, 7), std::array<std::int32_t, 1>{7},
                gltfx_pcg32{0x2b47fed88766bb05ULL, 0x6dULL});
    check_draws(pcg_42_54(), i64_of(7, 7), std::array<std::int64_t, 1>{7},
                gltfx_pcg32{0x8b33296d19bf5b4eULL, 0x6dULL});
    check_draws(xoshiro_1234(), i32_of(7, 7), std::array<std::int32_t, 1>{7}, k_x1234_one_draw);
    check_draws(xoshiro_1234(), i64_of(7, 7), std::array<std::int64_t, 1>{7}, k_x1234_one_draw);
    check_draws(xoshiro_zero(), i32_of(7, 7), std::array<std::int32_t, 1>{7}, k_zero_one_draw);
    check_draws(xoshiro_zero(), i64_of(7, 7), std::array<std::int64_t, 1>{7}, k_zero_one_draw);
}

// Each excluded end converts to the same closed interval, so sequence and state are the same.
GLINTFX_TEST(excluded_ends_match_the_closed_interval) {
    const std::array<std::int32_t, 8> pcg32 = {4, 3, 5, 4, 5, 5, 5, 4};
    const std::array<std::int64_t, 8> pcg64 = {4, 5, 5, 5, 6, 2, 6, 2};
    const std::array<std::int32_t, 8> x32 = {1, 1, 1, 6, 3, 4, 1, 5};
    const std::array<std::int64_t, 8> x64 = {1, 1, 1, 1, 1, 6, 3, 4};
    const auto high = gltfx_rng_bounds::exclude_high;
    const auto low = gltfx_rng_bounds::exclude_low;
    const auto both = gltfx_rng_bounds::exclude_both;
    check_draws(pcg_42_54(), i32_of(1, 7, high), pcg32, k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(0, 6, low), pcg32, k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(0, 7, both), pcg32, k_pcg_after_8);
    check_draws(pcg_42_54(), i64_of(1, 7, high), pcg64, k_pcg_after_16);
    check_draws(pcg_42_54(), i64_of(0, 6, low), pcg64, k_pcg_after_16);
    check_draws(pcg_42_54(), i64_of(0, 7, both), pcg64, k_pcg_after_16);
    check_draws(xoshiro_1234(), i32_of(1, 7, high), x32, k_x1234_small);
    check_draws(xoshiro_1234(), i32_of(0, 6, low), x32, k_x1234_small);
    check_draws(xoshiro_1234(), i32_of(0, 7, both), x32, k_x1234_small);
    check_draws(xoshiro_1234(), i64_of(1, 7, high), x64, k_x1234_wide);
    check_draws(xoshiro_1234(), i64_of(0, 6, low), x64, k_x1234_wide);
    check_draws(xoshiro_1234(), i64_of(0, 7, both), x64, k_x1234_wide);
}

GLINTFX_TEST(excluded_ends_of_the_whole_range_do_not_overflow) {
    check_draws(pcg_42_54(), i32_of(k_min32, k_max32, gltfx_rng_bounds::exclude_both),
                std::array<std::int32_t, 8>{559678134, -79170551, 974992175, 64156306, 1067743306,
                                            1273847917, 1069982636, 19922796},
                k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(k_min32, k_max32, gltfx_rng_bounds::exclude_high),
                std::array<std::int32_t, 8>{559678134, -79170552, 974992175, 64156306, 1067743306,
                                            1273847917, 1069982636, 19922796},
                k_pcg_after_8);
    check_draws(pcg_42_54(), i32_of(k_min32, k_max32, gltfx_rng_bounds::exclude_low),
                std::array<std::int32_t, 8>{559678135, -79170551, 974992176, 64156307, 1067743307,
                                            1273847918, 1069982637, 19922797},
                k_pcg_after_8);
    check_draws(pcg_42_54(), i64_of(k_min64, k_max64, gltfx_rng_bounds::exclude_both),
                std::array<std::int64_t, 8>{2403799288179586056LL, 4187559511987516050LL,
                                            4585922587509219437LL, 4595540435370245996LL,
                                            7358653483433085839LL, -5558700889079794183LL,
                                            7888169260699239452LL, -6079556207358803573LL},
                k_pcg_after_16);
    check_draws(xoshiro_1234(), i32_of(k_min32, k_max32, gltfx_rng_bounds::exclude_both),
                std::array<std::int32_t, 8>{-1864368128, -1864321508, -2005925348, 1618068417,
                                            -173971186, 319383642, -1471202110, 1222068479},
                k_x1234_small);
    check_draws(xoshiro_1234(), i64_of(k_min64, k_max64, gltfx_rng_bounds::exclude_low),
                std::array<std::int64_t, 8>{-9223372036854764288LL, -9223372035344797568LL,
                                            -8007400137464701568LL, -8007199902314488448LL,
                                            -8615383764098110208LL, 6949550941779783817LL,
                                            -747200550161742976LL, 1371742302742782969LL},
                k_x1234_wide);
}

GLINTFX_TEST(between_stays_inside_the_chosen_ends) {
    gltfx_pcg32 pcg = pcg_42_54();
    gltfx_xoshiro256ss x = xoshiro_1234();
    int outside = 0;
    for (int i = 0; i < 10000; ++i) {
        const auto a = glintfx::gltfx_rng_i32_between(pcg, -3, 3);
        const auto b = glintfx::gltfx_rng_i64_between(x, -3, 3, gltfx_rng_bounds::exclude_both);
        const auto c = glintfx::gltfx_rng_i32_between(x, 0, 4, gltfx_rng_bounds::exclude_high);
        const auto d = glintfx::gltfx_rng_i64_between(pcg, 0, 4, gltfx_rng_bounds::exclude_low);
        outside += (a < -3 || a > 3) ? 1 : 0;
        outside += (b < -2 || b > 2) ? 1 : 0;
        outside += (c < 0 || c > 3) ? 1 : 0;
        outside += (d < 1 || d > 4) ? 1 : 0;
    }
    GLINTFX_CHECK_EQ(outside, 0);
}
