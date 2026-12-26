// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include <glintfx/core/rng.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "rng_draw_check.hpp"

// rng_shuffle_test.cpp - RNG-DIST-COMPLETE: the in-place shuffle. Oracle hashes:
// rng_draw_check.hpp.

namespace {

using glintfx::gltfx_pcg32;
using glintfx::gltfx_xoshiro256ss;
using rng_test_support::pcg_42_54;
using rng_test_support::xoshiro_1234;
using rng_test_support::xoshiro_zero;

using ten = std::array<int, 10>;
constexpr ten k_identity = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
constexpr ten k_pcg_permutation = {0, 7, 1, 2, 9, 8, 3, 5, 4, 6};
constexpr ten k_x1234_permutation = {1, 3, 4, 7, 5, 2, 6, 8, 9, 0};
constexpr ten k_zero_permutation = {3, 5, 1, 4, 7, 6, 2, 8, 9, 0};

template <typename Items>
concept can_shuffle = requires(gltfx_pcg32 &gen, Items &&items) {
    glintfx::gltfx_rng_shuffle(gen, std::forward<Items>(items));
};

struct throwing_swap {
    int value = 0;
    // Never called: the concept only asks about it, in an unevaluated context.
    // NOLINTBEGIN(bugprone-unsafe-to-allow-exceptions) reason: the throwing swap is the case.
    [[maybe_unused]] friend void swap(throwing_swap & /*a*/,
                                      throwing_swap & /*b*/) noexcept(false) {}
    // NOLINTEND(bugprone-unsafe-to-allow-exceptions) reason: closes the block above.
};

static_assert(can_shuffle<std::vector<int> &>);
static_assert(can_shuffle<std::span<int>>);
static_assert(!can_shuffle<const std::vector<int> &>);
static_assert(!can_shuffle<std::span<const int>>);
static_assert(!can_shuffle<std::vector<throwing_swap> &>);
static_assert(noexcept(glintfx::gltfx_rng_shuffle(std::declval<gltfx_pcg32 &>(),
                                                  std::declval<std::vector<int> &>())));

} // namespace

GLINTFX_TEST(shuffle_gives_the_frozen_permutation_and_state) {
    gltfx_pcg32 pcg = pcg_42_54();
    ten items = k_identity;
    glintfx::gltfx_rng_shuffle(pcg, items);
    GLINTFX_CHECK(items == k_pcg_permutation);
    GLINTFX_CHECK(pcg == (gltfx_pcg32{0x91723b7b84518c9dULL, 0x6dULL}));
    gltfx_xoshiro256ss x = xoshiro_1234();
    items = k_identity;
    glintfx::gltfx_rng_shuffle(x, items);
    GLINTFX_CHECK(items == k_x1234_permutation);
    GLINTFX_CHECK(x == (gltfx_xoshiro256ss{{0xa071658e4085f043ULL, 0x781ed01a804fc02aULL,
                                            0xc00e199040a0a03dULL, 0x4651f78064f0d8a0ULL}}));
    gltfx_xoshiro256ss zero = xoshiro_zero();
    items = k_identity;
    glintfx::gltfx_rng_shuffle(zero, items);
    GLINTFX_CHECK(items == k_zero_permutation);
    GLINTFX_CHECK(zero == (gltfx_xoshiro256ss{{0x081083030020400cULL, 0x060d210400622004ULL,
                                               0x440402458040a005ULL, 0x0411200110606008ULL}}));
    ten sorted = items;
    std::sort(sorted.begin(), sorted.end());
    GLINTFX_CHECK(sorted == k_identity);
}

GLINTFX_TEST(shuffle_of_zero_or_one_item_draws_nothing) {
    gltfx_pcg32 pcg = pcg_42_54();
    gltfx_xoshiro256ss zero = xoshiro_zero();
    std::vector<int> empty;
    std::array<int, 1> one = {5};
    glintfx::gltfx_rng_shuffle(pcg, empty);
    glintfx::gltfx_rng_shuffle(pcg, one);
    glintfx::gltfx_rng_shuffle(zero, empty);
    glintfx::gltfx_rng_shuffle(zero, one);
    GLINTFX_CHECK(empty.empty());
    GLINTFX_CHECK_EQ(one[0], 5);
    GLINTFX_CHECK(pcg == pcg_42_54());
    GLINTFX_CHECK(zero == xoshiro_zero());
}

GLINTFX_TEST(shuffle_takes_any_random_access_list) {
    std::vector<int> vector(k_identity.begin(), k_identity.end());
    int plain[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    ten behind_span = k_identity;
    gltfx_pcg32 a = pcg_42_54();
    gltfx_pcg32 b = pcg_42_54();
    gltfx_pcg32 c = pcg_42_54();
    glintfx::gltfx_rng_shuffle(a, vector);
    glintfx::gltfx_rng_shuffle(b, plain);
    glintfx::gltfx_rng_shuffle(c, std::span<int>(behind_span));
    GLINTFX_CHECK(std::equal(vector.begin(), vector.end(), k_pcg_permutation.begin()));
    GLINTFX_CHECK(std::equal(std::begin(plain), std::end(plain), k_pcg_permutation.begin()));
    GLINTFX_CHECK(behind_span == k_pcg_permutation);
}
