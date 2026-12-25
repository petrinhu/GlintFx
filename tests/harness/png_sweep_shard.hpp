// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

// png_sweep_shard.hpp - the partition of png_hostile_sweep_test into its shards, by VARIANT (shared
// by the sweep and by png_hostile_sweep_shard_union_test, so both cut the same universe the same
// way).
//
// The universe is the chunk fixtures followed by the kit fixtures. Its variants are numbered in
// that order, fixture by fixture: fixture f has variants_of(size_f) variants, and they take the
// global numbers [start_f, start_f + variants_of(size_f)). The whole universe has `total` variants.
// Shard i of N takes the contiguous global range [total*i/N, total*(i+1)/N): the ranges cover every
// variant once, with no repetition and no gap, and differ in size by at most one variant. A single
// fixture may be cut across shards: the largest fixture is about 46% of the work, so no split by
// whole fixture meets the CI bound.
//
// Deterministic: the same universe always gives the same ranges.

namespace glintfx::test {

// The variants one fixture of `size` bytes yields: a cut at each length 0..size, and each byte
// replaced by each of three fills. The work weight of the fixture, and the count of its variants.
constexpr std::size_t variants_of(std::size_t size) noexcept { return (size + 1) + 3 * size; }

// The part of one fixture that a shard sweeps: its local variants first, first + stride, ..., below
// end.
struct variant_slice {
    std::size_t fixture = 0; // universe index: chunk fixtures first, then kit fixtures
    std::size_t first = 0;
    std::size_t stride = 1;
    std::size_t end = 0;
};

// How many variants the slice sweeps.
[[nodiscard]] constexpr std::size_t slice_count(const variant_slice &slice) noexcept {
    return slice.first < slice.end ? (slice.end - slice.first + slice.stride - 1) / slice.stride
                                   : 0;
}

// The variants of the whole universe, as variants_of counts them, in universe order.
[[nodiscard]] inline std::size_t total_variants(const std::vector<std::size_t> &variants) noexcept {
    std::size_t total = 0;
    for (const std::size_t count : variants) {
        total += count;
    }
    return total;
}

// The slices that shard `shard` of `shard_count` sweeps, in universe order. `variants[f]` is the
// variant count of universe fixture f. Shard i takes the global variants g with g % shard_count ==
// i, where g is the variant number over the whole universe (fixture by fixture, in order).
// Interleaved on purpose: the cost of a variant varies by its place in the file, so a contiguous
// range can hold all the costly part.
[[nodiscard]] inline std::vector<variant_slice>
shard_slices(const std::vector<std::size_t> &variants, std::size_t shard, std::size_t shard_count) {
    std::vector<variant_slice> slices;
    std::size_t fixture_begin = 0;
    for (std::size_t fixture = 0; fixture < variants.size(); ++fixture) {
        // The first local variant whose global number is congruent to `shard`.
        const std::size_t first = (shard + shard_count - fixture_begin % shard_count) % shard_count;
        if (first < variants[fixture]) {
            slices.push_back(variant_slice{fixture, first, shard_count, variants[fixture]});
        }
        fixture_begin += variants[fixture];
    }
    return slices;
}

} // namespace glintfx::test
