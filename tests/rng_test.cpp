// SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <print>
#include <type_traits>

#include <glintfx/core/rng.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// rng_test.cpp - RNG-PCG32 (TODO.md W9-D, GL-20 red before green): the
// PCG-XSH-RR 64/32 slice of the core random generators. The published round-one
// vector of the PCG author (seed 42, stream 54,
// https://www.pcg-random.org/using-pcg-c-basic.html, read on 23/12/2026) is the
// external trap; the remaining cases are invariants of the public contract. The
// stream-1 vector (test 5 of the specification) comes from an independent
// oracle, not from this implementation: its source, date and file hash are
// recorded at the case that asserts it.

namespace {

constexpr std::size_t k_seeded_values = 6;

// Round-one output of the PCG author's demonstration program, seeded with (42,
// 54).
constexpr std::array<std::uint32_t, k_seeded_values> k_published_seed42_stream54 = {
    0xa15c02b7u, 0x7b47f409u, 0xba1d3330u, 0x83d2f293u, 0xbfa4784bu, 0xcbed606eu};

// Oracle vector for seed 42, stream 1: eight outputs of an independent oracle
// written in Python from the PCG paper's description
// (https://www.pcg-random.org/paper.html, read on 23/12/2026), calibrated
// before it served: it reproduces the published G1, G2 and G3 vectors (24 of
// 24). The oracle script's sha256 is
// c13673819fef8e39a7a2bc7a6776896a3d16dcb463310eabcddd7ece328f327d.
constexpr std::size_t k_oracle_values = 8;
constexpr std::array<std::uint32_t, k_oracle_values> k_oracle_seed42_stream1 = {
    0x4df1ccf9u, 0xe5838752u, 0x58ed9e10u, 0xf3e37b51u,
    0xe7664374u, 0x6afde4a8u, 0x8712391eu, 0x738fc318u};

} // namespace

// The layout is part of the contract (save and replay). Both checks run: the
// compiler one fails the build, the runtime one keeps the case from passing
// with an empty body.
static_assert(sizeof(glintfx::gltfx_pcg32) == 16, "gltfx_pcg32 footprint is frozen ABI");
static_assert(alignof(glintfx::gltfx_pcg32) == 8, "gltfx_pcg32 alignment is frozen ABI");
static_assert(std::is_trivially_copyable_v<glintfx::gltfx_pcg32>,
              "gltfx_pcg32 must stay trivially copyable (copy is the "
              "save/replay feature)");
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
    // A loop that compared nothing would pass the case above; the count makes
    // that visible.
    GLINTFX_CHECK_EQ(checked, k_seeded_values);
    std::println("MEASURED rng_test.g1_pcg32_42_54={:#010x} {:#010x} {:#010x} "
                 "{:#010x} {:#010x} {:#010x}",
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
    std::println("MEASURED rng_test.pcg32_42_1={:#010x} {:#010x} {:#010x} "
                 "{:#010x} {:#010x} {:#010x} "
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
    // Same seed, different stream: the first value already differs. A next() that
    // ignores the stream would make these two equal.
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

    // The clone consumed its own copy; the original continues exactly as a fresh
    // replay does.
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
    // The aggregate can be built by hand (the layout is public), so an even
    // increment must behave exactly like its odd neighbour: next() forces bit 0
    // on every step (D-RNG-2 of the plan).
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

// ---------------------------------------------------------------------------------------------
// RNG-XOSHIRO (TODO.md W9-D, GL-20): SplitMix64, xoshiro256** and
// gltfx_seed_derive. The published vectors are the external trap: G2 is the ten
// values of the xoshiro256** reference (state {1,2,3,4}), read on 23/12/2026
// from https://github.com/rust-random/rngs (crate rand_xoshiro, file
// src/xoshiro256starstar.rs, MIT/Apache-2.0). G3 is the SplitMix64 reference
// (seed 1477776061723855037, file src/splitmix64.rs of the same repository,
// read on 23/12/2026). The algorithms are the public description of Blackman
// and Vigna (https://prng.di.unimi.it/, read on 23/12/2026); nothing is copied
// (GL-29). The values the published vectors do not cover (seeded(), the jumps,
// and stream 1 of PCG) come from the independent oracle, not from this
// implementation: oraculo.py, sha256
// c13673819fef8e39a7a2bc7a6776896a3d16dcb463310eabcddd7ece328f327d, written
// from the paper and the page above and from arXiv 1805.10941 (Lemire),
// calibrated before it served: it reproduces G1, G2 and G3 (24 of 24). The
// oracle is a reproduction check, not a second copy of this code.
//
// SEEDING AND THE FAMILIES. The 256-bit state of xoshiro256** is filled by four
// SplitMix64 outputs in order (w0 first), as the authors recommend;
// gltfx_seed_derive(parent, id) is the SplitMix64 output number id+1 from
// parent, so siblings get distinct seeds, not only distinct streams.

namespace {

constexpr std::size_t k_g2_values = 10;
constexpr std::array<std::uint64_t, k_g2_values> k_published_xoshiro_1234 = {
    11520ULL,
    0ULL,
    1509978240ULL,
    1215971899390074240ULL,
    1216172134540287360ULL,
    607988272756665600ULL,
    16172922978634559625ULL,
    8476171486693032832ULL,
    10595114339597558777ULL,
    2904607092377533576ULL};

constexpr std::uint64_t k_g3_seed = 1477776061723855037ULL;
constexpr std::size_t k_g3_values = 8;
constexpr std::array<std::uint64_t, k_g3_values> k_published_splitmix_g3 = {
    1985237415132408290ULL,  2979275885539914483ULL,  13511426838097143398ULL,
    8488337342461049707ULL,  15141737807933549159ULL, 17093170987380407015ULL,
    16389528042912955399ULL, 13177319091862933652ULL};

// Oracle vectors for gltfx_xoshiro256ss_seeded (state after seeding, then four
// outputs).
struct oracle_seeded_case {
    std::uint64_t seed = 0;
    std::array<std::uint64_t, 4> state = {};
    std::array<std::uint64_t, 4> outputs = {};
};

constexpr std::size_t k_oracle_seeded_cases = 4;
constexpr std::array<oracle_seeded_case, k_oracle_seeded_cases> k_oracle_seeded = {{
    {0ULL,
     {0xe220a8397b1dcdafULL, 0x6e789e6aa1b965f4ULL, 0x06c45d188009454fULL, 0xf88bb8a8724c81ecULL},
     {11091344671253066420ULL, 13793997310169335082ULL, 1900383378846508768ULL,
      7684712102626143532ULL}},
    {1ULL,
     {0x910a2dec89025cc1ULL, 0xbeeb8da1658eec67ULL, 0xf893a2eefb32555eULL, 0x71c18690ee42c90bULL},
     {12966619160104079557ULL, 9600361134598540522ULL, 10590380919521690900ULL,
      7218738570589545383ULL}},
    {42ULL,
     {0xbdd732262feb6e95ULL, 0x28efe333b266f103ULL, 0x47526757130f9f52ULL, 0x581ce1ff0e4ae394ULL},
     {1546998764402558742ULL, 6990951692964543102ULL, 12544586762248559009ULL,
      17057574109182124193ULL}},
    {18446744073709551615ULL,
     {0xe4d971771b652c20ULL, 0xe99ff867dbf682c9ULL, 0x382ff84cb27281e9ULL, 0x6d1db36ccba982d2ULL},
     {10328197420357168392ULL, 14156678507024973869ULL, 9357971779955476126ULL,
      13791585006304312367ULL}},
}};

// Oracle state after one jump and after two jumps, both from the state
// {1,2,3,4}.
constexpr std::array<std::uint64_t, 4> k_oracle_jump1 = {
    0x8c7a153956b5f3d1ULL, 0x701f1a713401d85eULL, 0x6527f66a65469085ULL, 0x8386b786c4408050ULL};
constexpr std::array<std::uint64_t, 4> k_oracle_jump2 = {
    0x46f0982578de9ff7ULL, 0xb1ba9f06c0b88626ULL, 0x0f85ed0825d9669dULL, 0x9764a25d66e64f2cULL};

} // namespace

// Test 13 (specification): the two new families are trivially copyable, with
// frozen sizes.
static_assert(sizeof(glintfx::gltfx_splitmix64) == 8, "gltfx_splitmix64 footprint is frozen ABI");
static_assert(alignof(glintfx::gltfx_splitmix64) == 8, "gltfx_splitmix64 alignment is frozen ABI");
static_assert(std::is_trivially_copyable_v<glintfx::gltfx_splitmix64>,
              "gltfx_splitmix64 must stay trivially copyable");
static_assert(sizeof(glintfx::gltfx_xoshiro256ss) == 32,
              "gltfx_xoshiro256ss footprint is frozen ABI");
static_assert(alignof(glintfx::gltfx_xoshiro256ss) == 8,
              "gltfx_xoshiro256ss alignment is frozen ABI");
static_assert(std::is_trivially_copyable_v<glintfx::gltfx_xoshiro256ss>,
              "gltfx_xoshiro256ss must stay trivially copyable");
// D-OS-7: the state fields are stored in the host byte order; the supported
// targets are little-endian.
static_assert(std::endian::native == std::endian::little,
              "rng state is saved in host order; the supported targets are "
              "little-endian (D-OS-7)");

// Test 14 (specification): the two families do not convert into each other, in
// either direction.
static_assert(!std::is_convertible_v<glintfx::gltfx_pcg32, glintfx::gltfx_xoshiro256ss>,
              "PCG32 must not convert to xoshiro256**");
static_assert(!std::is_convertible_v<glintfx::gltfx_xoshiro256ss, glintfx::gltfx_pcg32>,
              "xoshiro256** must not convert to PCG32");
static_assert(!std::is_constructible_v<glintfx::gltfx_xoshiro256ss, glintfx::gltfx_pcg32>,
              "PCG32 must not construct xoshiro256**");
static_assert(!std::is_constructible_v<glintfx::gltfx_pcg32, glintfx::gltfx_xoshiro256ss>,
              "xoshiro256** must not construct PCG32");
static_assert(!std::is_convertible_v<glintfx::gltfx_splitmix64, glintfx::gltfx_xoshiro256ss>,
              "SplitMix64 must not convert to xoshiro256**");

// Test 4: SplitMix64 from the published seed reproduces the published values
// (G3).
GLINTFX_TEST(splitmix64_reproduces_published_g3) {
    glintfx::gltfx_splitmix64 gen{k_g3_seed};
    std::array<std::uint64_t, k_g3_values> got{};
    for (std::size_t i = 0; i < got.size(); ++i) {
        got[i] = glintfx::gltfx_splitmix64_next(gen);
    }
    std::size_t checked = 0;
    for (std::size_t i = 0; i < k_published_splitmix_g3.size(); ++i) {
        GLINTFX_CHECK_EQ(got[i], k_published_splitmix_g3[i]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_g3_values);
    std::println("MEASURED rng_test.g3_splitmix={:#018x} {:#018x} {:#018x} "
                 "{:#018x} {:#018x} "
                 "{:#018x} {:#018x} {:#018x}",
                 got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7]);
}

// Decision D-OS-2: gltfx_seed_derive(parent, id) is SplitMix64 output id+1 from
// parent. Presa ao G3: the eight children of the G3 seed are the eight
// published SplitMix64 values.
GLINTFX_TEST(seed_derive_children_of_g3_seed_are_the_published_values) {
    std::size_t checked = 0;
    std::array<std::uint64_t, k_g3_values> got{};
    for (std::size_t id = 0; id < k_g3_values; ++id) {
        got[id] = glintfx::gltfx_seed_derive(k_g3_seed, id);
        GLINTFX_CHECK_EQ(got[id], k_published_splitmix_g3[id]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_g3_values);
    std::println("MEASURED rng_test.seed_derive_g3={:#018x} {:#018x} {:#018x} "
                 "{:#018x} {:#018x} "
                 "{:#018x} {:#018x} {:#018x}",
                 got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7]);
}

// G2: xoshiro256** from the state {1,2,3,4} reproduces the ten published
// reference values.
GLINTFX_TEST(xoshiro256ss_reproduces_published_g2) {
    glintfx::gltfx_xoshiro256ss gen{{1ULL, 2ULL, 3ULL, 4ULL}};
    std::array<std::uint64_t, k_g2_values> got{};
    for (std::size_t i = 0; i < got.size(); ++i) {
        got[i] = glintfx::gltfx_xoshiro256ss_next(gen);
    }
    std::size_t checked = 0;
    for (std::size_t i = 0; i < k_published_xoshiro_1234.size(); ++i) {
        GLINTFX_CHECK_EQ(got[i], k_published_xoshiro_1234[i]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_g2_values);
    std::println("MEASURED rng_test.g2_xoshiro_1234={:#018x} {:#018x} {:#018x} "
                 "{:#018x} {:#018x} "
                 "{:#018x} {:#018x} {:#018x} {:#018x} {:#018x}",
                 got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7], got[8], got[9]);
}

// G4 (test 6 of the specification): seeded() fills the state from SplitMix64 in
// order w0..w3 and the four outputs that follow match the oracle, for seeds 0,
// 1, 42 and 2^64-1.
GLINTFX_TEST(xoshiro256ss_seeded_matches_oracle_state_and_outputs) {
    std::size_t checked = 0;
    for (const oracle_seeded_case &expected : k_oracle_seeded) {
        glintfx::gltfx_xoshiro256ss gen = glintfx::gltfx_xoshiro256ss_seeded(expected.seed);
        for (std::size_t w = 0; w < 4; ++w) {
            GLINTFX_CHECK_EQ(gen.words[w], expected.state[w]);
        }
        for (std::size_t i = 0; i < 4; ++i) {
            GLINTFX_CHECK_EQ(glintfx::gltfx_xoshiro256ss_next(gen), expected.outputs[i]);
            ++checked;
        }
    }
    GLINTFX_CHECK_EQ(checked, k_oracle_seeded_cases * 4);
}

// Test 7: jump() moves the state to the oracle's jump-1 state, and two jumps to
// the jump-2 state.
GLINTFX_TEST(xoshiro256ss_jump_matches_oracle) {
    glintfx::gltfx_xoshiro256ss once{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss_jump(once);
    std::size_t checked = 0;
    for (std::size_t w = 0; w < 4; ++w) {
        GLINTFX_CHECK_EQ(once.words[w], k_oracle_jump1[w]);
        ++checked;
    }
    glintfx::gltfx_xoshiro256ss twice{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss_jump(twice);
    glintfx::gltfx_xoshiro256ss_jump(twice);
    for (std::size_t w = 0; w < 4; ++w) {
        GLINTFX_CHECK_EQ(twice.words[w], k_oracle_jump2[w]);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 8u);
    std::println("MEASURED rng_test.xoshiro_jump1={:#018x} {:#018x} {:#018x} {:#018x}",
                 once.words[0], once.words[1], once.words[2], once.words[3]);
}

// Test 7 (specification): after jump() the sequence diverges from the unjumped
// one, and two generators from the same state that both jump coincide.
GLINTFX_TEST(xoshiro256ss_jump_diverges_and_equal_jumps_agree) {
    glintfx::gltfx_xoshiro256ss plain{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss jumped_a{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss jumped_b{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss_jump(jumped_a);
    glintfx::gltfx_xoshiro256ss_jump(jumped_b);
    // The first value after a jump differs from the first value without it; a
    // jump() that does nothing would make these equal. Both jumped twins draw
    // their first value before the loop, so the pairs below stay in step.
    const std::uint64_t plain_first = glintfx::gltfx_xoshiro256ss_next(plain);
    const std::uint64_t jumped_first = glintfx::gltfx_xoshiro256ss_next(jumped_a);
    const std::uint64_t twin_first = glintfx::gltfx_xoshiro256ss_next(jumped_b);
    GLINTFX_CHECK(plain_first != jumped_first);
    GLINTFX_CHECK_EQ(jumped_first, twin_first);
    std::size_t checked = 0;
    constexpr std::size_t k_count = 16;
    for (std::size_t i = 0; i < k_count; ++i) {
        GLINTFX_CHECK_EQ(glintfx::gltfx_xoshiro256ss_next(jumped_a),
                         glintfx::gltfx_xoshiro256ss_next(jumped_b));
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_count);
}

// Test 1 (specification): same seed gives the same sequence for xoshiro256**.
GLINTFX_TEST(xoshiro256ss_same_seed_gives_the_same_sequence) {
    glintfx::gltfx_xoshiro256ss first = glintfx::gltfx_xoshiro256ss_seeded(42u);
    glintfx::gltfx_xoshiro256ss second = glintfx::gltfx_xoshiro256ss_seeded(42u);
    constexpr std::size_t k_count = 64;
    std::size_t checked = 0;
    for (std::size_t i = 0; i < k_count; ++i) {
        GLINTFX_CHECK_EQ(glintfx::gltfx_xoshiro256ss_next(first),
                         glintfx::gltfx_xoshiro256ss_next(second));
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_count);
}

// Test 3 (specification): a copy in the middle of the sequence branches and
// does not touch the original.
GLINTFX_TEST(xoshiro256ss_copy_branches_and_leaves_the_original_alone) {
    glintfx::gltfx_xoshiro256ss original = glintfx::gltfx_xoshiro256ss_seeded(7u);
    for (int i = 0; i < 10; ++i) {
        (void)glintfx::gltfx_xoshiro256ss_next(original);
    }
    glintfx::gltfx_xoshiro256ss clone = original;
    constexpr std::size_t k_branch = 16;
    std::array<std::uint64_t, k_branch> reference{};
    for (std::size_t i = 0; i < k_branch; ++i) {
        reference[i] = glintfx::gltfx_xoshiro256ss_next(original);
    }
    std::size_t clone_checked = 0;
    for (std::size_t i = 0; i < k_branch; ++i) {
        GLINTFX_CHECK_EQ(glintfx::gltfx_xoshiro256ss_next(clone), reference[i]);
        ++clone_checked;
    }
    GLINTFX_CHECK_EQ(clone_checked, k_branch);
}

// Test 8 (specification): the public seeder never produces the all-zero state.
// This is the sample of the public path; the guard itself is tested directly in
// rng_atoms_test.
GLINTFX_TEST(xoshiro256ss_public_seeder_never_yields_all_zero_state) {
    std::size_t checked = 0;
    for (const oracle_seeded_case &expected : k_oracle_seeded) {
        glintfx::gltfx_xoshiro256ss gen = glintfx::gltfx_xoshiro256ss_seeded(expected.seed);
        const bool all_zero =
            gen.words[0] == 0 && gen.words[1] == 0 && gen.words[2] == 0 && gen.words[3] == 0;
        GLINTFX_CHECK(!all_zero);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, k_oracle_seeded_cases);
}
