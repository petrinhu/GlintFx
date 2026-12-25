// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <print>
#include <vector>

#include "glintfx/image/png_decode.hpp"
#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/png_sweep_shard.hpp"
#include "harness/test_registry.hpp"

// png_hostile_sweep_shard_union_test.cpp - the partition of png_hostile_sweep_test into its shards,
// by variant. The sweep runs in GLINTFX_PNG_SWEEP_SHARDS ctest entries
// (png_hostile_sweep_test_shard_<i>). Every variant of the universe (chunk fixtures, then kit
// fixtures, each fixture's variants in order) belongs to exactly one shard
// (harness/png_sweep_shard.hpp). This test runs on every job, decodes nothing, and proves: every
// global variant is covered once (no repetition, no gap), every shard covers some, the total is the
// sum of the variants of the universe, and the group of calls without a buffer exists in the
// universe.

namespace glintfx::test_support {
#include "fixtures/png/png_fixtures.inc"

namespace {

// The buffer cap of png_hostile_sweep_test.cpp (k_buffer_cap): a decode whose pixels ask for more
// is given no buffer, and that group of calls must exist in the universe.
constexpr std::size_t k_buffer_cap = std::size_t{16} << 20;

// The variants of every fixture of the universe, in universe order (chunk fixtures, then kit
// fixtures).
std::vector<std::size_t> universe_variants() {
    std::vector<std::size_t> variants;
    for (const png_hostile_fixture &fixture : k_png_fixtures) {
        variants.push_back(glintfx::test::variants_of(fixture.file.size()));
    }
    for (const png_decode_fixture *record : decode_kit_all()) {
        variants.push_back(glintfx::test::variants_of(kit_file(*record).size()));
    }
    return variants;
}

// How many kit fixtures ask for more pixels than the cap (the decode_sizes call, read-only).
std::size_t fixtures_without_buffer() {
    std::size_t wide = 0;
    for (const png_decode_fixture *record : decode_kit_all()) {
        const auto sized = glintfx::image::gltfx_png_decode_sizes(
            kit_file(*record), glintfx::image::gltfx_png_output_format::rgba8,
            kit_options(*record));
        if (sized.has_value() && sized.value().min_pixels_bytes > k_buffer_cap) {
            ++wide;
        }
    }
    return wide;
}

} // namespace

GLINTFX_TEST(shards_cover_every_variant_of_the_fixture_universe_once) {
    constexpr std::size_t shard_count = GLINTFX_PNG_SWEEP_SHARDS;
    static_assert(shard_count >= 1, "the sweep needs at least one shard");
    const std::vector<std::size_t> variants = universe_variants();
    const std::size_t total = glintfx::test::total_variants(variants);
    GLINTFX_CHECK(total > 0);

    // The first global variant of each fixture.
    std::vector<std::size_t> fixture_begin(variants.size(), 0);
    for (std::size_t fixture = 1; fixture < variants.size(); ++fixture) {
        fixture_begin[fixture] = fixture_begin[fixture - 1] + variants[fixture - 1];
    }

    // Each global variant counted once over all shards: a repeated variant is a count of 2, a gap
    // is a 0.
    std::vector<std::uint8_t> covered(total, 0);
    std::size_t covered_total = 0;
    for (std::size_t shard = 0; shard < shard_count; ++shard) {
        std::size_t shard_variants = 0;
        for (const glintfx::test::variant_slice &slice :
             glintfx::test::shard_slices(variants, shard, shard_count)) {
            for (std::size_t local = slice.first; local < slice.end; local += slice.stride) {
                const std::size_t global = fixture_begin[slice.fixture] + local;
                if (covered[global] < 2) {
                    ++covered[global];
                }
                ++shard_variants;
            }
        }
        std::println("shard {}/{}: variantes {} de {}", shard, shard_count, shard_variants, total);
        // GL-40: a shard with no variant sweeps nothing, and that fails.
        GLINTFX_CHECK(shard_variants > 0);
        covered_total += shard_variants;
    }

    std::size_t repeated = 0;
    std::size_t gaps = 0;
    for (const std::uint8_t count : covered) {
        if (count == 0) {
            ++gaps;
        } else if (count > 1) {
            ++repeated;
        }
    }
    std::println("uniao: variantes cobertas {} de {}, repetidas {}, faltando {}", covered_total,
                 total, repeated, gaps);
    GLINTFX_CHECK_EQ(covered_total, total);
    GLINTFX_CHECK_EQ(repeated, std::size_t{0});
    GLINTFX_CHECK_EQ(gaps, std::size_t{0});

    // GL-40: the group of calls without a buffer exists in the universe, so some shard must sweep
    // it.
    const std::size_t wide = fixtures_without_buffer();
    std::println("uniao: fixturas sem buffer no universo {}", wide);
    GLINTFX_CHECK(wide > 0);
}

} // namespace glintfx::test_support
