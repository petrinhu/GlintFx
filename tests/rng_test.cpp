// SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <type_traits>

#include <glintfx/core/rng.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// rng_test.cpp - RNG-PCG32 (TODO.md W9-D, GL-20 red before green): the PCG-XSH-RR 64/32 slice of
// the core random generators. The published round-one vector of the PCG author (seed 42, stream 54,
// https://www.pcg-random.org/using-pcg-c-basic.html, read on 23/12/2026) is the external trap; the
// remaining cases are invariants of the public contract. The stream-1 vector (test 5 of the
// specification) comes from an independent oracle, not from this implementation: its source, date
// and file hash are recorded at the case that asserts it.

namespace {

constexpr std::size_t k_seeded_values = 6;

// Round-one output of the PCG author's demonstration program, seeded with (42, 54).
constexpr std::array<std::uint32_t, k_seeded_values> k_published_seed42_stream54 = {
    0xa15c02b7u, 0x7b47f409u, 0xba1d3330u, 0x83d2f293u, 0xbfa4784bu, 0xcbed606eu};

// Oracle vector for seed 42, stream 1: eight outputs of an independent oracle written in Python
// from the PCG paper's description (https://www.pcg-random.org/paper.html, read on 23/12/2026),
// calibrated before it served: it reproduces the published G1, G2 and G3 vectors (24 of 24). The
// oracle script's sha256 is c13673819fef8e39a7a2bc7a6776896a3d16dcb463310eabcddd7ece328f327d.
constexpr std::size_t k_oracle_values = 8;
constexpr std::array<std::uint32_t, k_oracle_values> k_oracle_seed42_stream1 = {
    0x4df1ccf9u, 0xe5838752u, 0x58ed9e10u, 0xf3e37b51u,
    0xe7664374u, 0x6afde4a8u, 0x8712391eu, 0x738fc318u};

} // namespace

// The layout is part of the contract (save and replay). Both checks run: the compiler one fails the
// build, the runtime one keeps the case from passing with an empty body.
static_assert(sizeof(glintfx::gltfx_pcg32) == 16, "gltfx_pcg32 footprint is frozen ABI");
static_assert(alignof(glintfx::gltfx_pcg32) == 8, "gltfx_pcg32 alignment is frozen ABI");
static_assert(std::is_trivially_copyable_v<glintfx::gltfx_pcg32>,
              "gltfx_pcg32 must stay trivially copyable (copy is the save/replay feature)");
static_assert(std::is_standard_layout_v<glintfx::gltfx_pcg32>,
              "gltfx_pcg32 must stay standard layout (fields are the serialized form)");

GLINTFX_TEST(pcg32_seeded_reproduces_published_round_one) {
    glintfx::gltfx_pcg32 gen = glintfx::gltfx_pcg32_seeded(42u, 54u);
    std::array<std::uint32_t, k_seeded_values> got{};
    for (std::size_t i = 0; i < got.size(); ++i) {
        got[i] = glintfx::gltfx_pcg32_next(gen);
    }
    std::size_t checked = 0;
    for (std::size_t i = 0; i < k_published_seed42_stream54.size(); ++i) {
        GLINTFX_CHECK_EQ(got[i], k_published_seed42_stream54[i]);
        ++checked;
    }
    // A loop that compared nothing would pass the case above; the count makes that visible.
    GLINTFX_CHECK_EQ(checked, k_seeded_values);
    std::println(
        "MEASURED rng_test.g1_pcg32_42_54={:#010x} {:#010x} {:#010x} {:#010x} {:#010x} {:#010x}",
        got[0], got[1], got[2], got[3], got[4], got[5]);
}

GLINTFX_TEST(pcg32_seeded_reproduces_oracle_stream_one) {
    glintfx::gltfx_pcg32 gen = glintfx::gltfx_pcg32_seeded(42u, 1u);
    std::array<std::uint32_t, k_oracle_values> got{};
    for (std::size_t i = 0; i < got.size(); ++i) {
        got[i] = glintfx::gltfx_pcg32_next(gen);
    }
    std::size_t checked = 0;
    for (std::size_t i = 0; i < k_oracle_seed42_stream1.size(); ++i) {
        GLINTFX_CHECK_EQ(got[i], k_oracle_seed42_stream1[i]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_oracle_values);
    std::println(
        "MEASURED rng_test.pcg32_42_1={:#010x} {:#010x} {:#010x} {:#010x} {:#010x} {:#010x} "
        "{:#010x} {:#010x}",
        got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7]);
}

GLINTFX_TEST(pcg32_same_seed_and_stream_gives_the_same_sequence) {
    glintfx::gltfx_pcg32 first = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_pcg32 second = glintfx::gltfx_pcg32_seeded(42u, 54u);
    constexpr std::size_t k_count = 64;
    std::size_t checked = 0;
    for (std::size_t i = 0; i < k_count; ++i) {
        GLINTFX_CHECK_EQ(glintfx::gltfx_pcg32_next(first), glintfx::gltfx_pcg32_next(second));
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_count);
}

GLINTFX_TEST(pcg32_stream_changes_the_sequence_from_the_first_value) {
    glintfx::gltfx_pcg32 stream_a = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_pcg32 stream_b = glintfx::gltfx_pcg32_seeded(42u, 55u);
    // Same seed, different stream: the first value already differs. A next() that ignores the
    // stream would make these two equal.
    GLINTFX_CHECK(glintfx::gltfx_pcg32_next(stream_a) != glintfx::gltfx_pcg32_next(stream_b));
}

GLINTFX_TEST(pcg32_copy_branches_and_leaves_the_original_alone) {
    glintfx::gltfx_pcg32 original = glintfx::gltfx_pcg32_seeded(7u, 3u);
    for (int i = 0; i < 10; ++i) {
        (void)glintfx::gltfx_pcg32_next(original);
    }
    glintfx::gltfx_pcg32 clone = original;

    constexpr std::size_t k_branch = 16;
    std::array<std::uint32_t, k_branch> reference{};
    for (std::size_t i = 0; i < k_branch; ++i) {
        reference[i] = glintfx::gltfx_pcg32_next(original);
    }
    // The clone reproduces the original from the copy point on.
    std::size_t clone_checked = 0;
    for (std::size_t i = 0; i < k_branch; ++i) {
        GLINTFX_CHECK_EQ(glintfx::gltfx_pcg32_next(clone), reference[i]);
        ++clone_checked;
    }
    GLINTFX_CHECK_EQ(clone_checked, k_branch);

    // The clone consumed its own copy; the original continues exactly as a fresh replay does.
    glintfx::gltfx_pcg32 replay = glintfx::gltfx_pcg32_seeded(7u, 3u);
    for (int i = 0; i < 10 + static_cast<int>(k_branch); ++i) {
        (void)glintfx::gltfx_pcg32_next(replay);
    }
    constexpr std::size_t k_after = 8;
    std::size_t after_checked = 0;
    for (std::size_t i = 0; i < k_after; ++i) {
        GLINTFX_CHECK_EQ(glintfx::gltfx_pcg32_next(original), glintfx::gltfx_pcg32_next(replay));
        ++after_checked;
    }
    GLINTFX_CHECK_EQ(after_checked, k_after);
}

GLINTFX_TEST(pcg32_forces_the_increment_low_bit_at_every_step) {
    // The aggregate can be built by hand (the layout is public), so an even increment must behave
    // exactly like its odd neighbour: next() forces bit 0 on every step (D-RNG-2 of the plan).
    glintfx::gltfx_pcg32 even_inc{0x1234567890abcdefULL, 108u};
    glintfx::gltfx_pcg32 odd_inc{0x1234567890abcdefULL, 109u};
    constexpr std::size_t k_count = 6;
    std::size_t checked = 0;
    for (std::size_t i = 0; i < k_count; ++i) {
        GLINTFX_CHECK_EQ(glintfx::gltfx_pcg32_next(even_inc), glintfx::gltfx_pcg32_next(odd_inc));
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_count);
}
