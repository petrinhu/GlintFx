// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>

#include <glintfx/core/rng.hpp>

// rng_standalone_test.cpp - RNG-SO-CABECALHO (GL-20/GL-40): a program that includes core/rng.hpp
// and runs WITHOUT linking the framework. Its target (tests/CMakeLists.txt) links no library and
// sees only include/, not the generated headers: an exported function, or export.hpp, in any of the
// generator headers stops the build here. It uses no test harness for the same reason.
//
// The reference bytes below are the saved-state format. They are fixed by hand arithmetic (the
// little-endian order of each word) and by one step of the PCG paper's seeding computed outside
// this code, never by printing what this implementation writes.

namespace {

int g_checked = 0;
int g_failed = 0;

void check(bool ok, const char *what) {
    ++g_checked;
    if (!ok) {
        ++g_failed;
        (void)std::fprintf(stderr, "FAIL: %s\n", what);
    }
}

void pcg32_bytes_are_the_fixed_format() {
    const glintfx::gltfx_pcg32 state{0x0102030405060708ULL, 0x1112131415161719ULL};
    const std::array<std::uint8_t, 16> reference = {0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
                                                    0x19, 0x17, 0x16, 0x15, 0x14, 0x13, 0x12, 0x11};
    check(glintfx::gltfx_pcg32_to_bytes(state) == reference, "pcg32 bytes of a hand-built state");
    check(glintfx::gltfx_pcg32_from_bytes(reference) == state, "pcg32 state from the bytes");
}

// gltfx_pcg32_seeded(42, 54) is, by the seeding of the paper, the state 0x185706b82c2e03f8 with
// increment 109. Restored from bytes it gives the author's published round one.
void pcg32_restored_from_bytes_continues_the_published_sequence() {
    const std::array<std::uint8_t, 16> saved = {0xf8, 0x03, 0x2e, 0x2c, 0xb8, 0x06, 0x57, 0x18,
                                                0x6d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    check(glintfx::gltfx_pcg32_to_bytes(glintfx::gltfx_pcg32_seeded(42u, 54u)) == saved,
          "seeded(42, 54) saves as the reference bytes");
    glintfx::gltfx_pcg32 gen = glintfx::gltfx_pcg32_from_bytes(saved);
    const std::array<std::uint32_t, 6> published = {0xa15c02b7u, 0x7b47f409u, 0xba1d3330u,
                                                    0x83d2f293u, 0xbfa4784bu, 0xcbed606eu};
    for (const std::uint32_t value : published) {
        check(glintfx::gltfx_pcg32_next(gen) == value, "published round one after restore");
    }
}

void splitmix64_bytes_are_the_fixed_format() {
    const glintfx::gltfx_splitmix64 state{1477776061723855037ULL};
    const std::array<std::uint8_t, 8> reference = {0xbd, 0x48, 0xa0, 0xa0, 0x7f, 0x1d, 0x82, 0x14};
    check(glintfx::gltfx_splitmix64_to_bytes(state) == reference, "splitmix64 bytes");
    glintfx::gltfx_splitmix64 restored = glintfx::gltfx_splitmix64_from_bytes(reference);
    check(restored == state, "splitmix64 state from the bytes");
    check(glintfx::gltfx_splitmix64_next(restored) == 1985237415132408290ULL,
          "splitmix64 published first value after restore");
}

void xoshiro256ss_restored_from_bytes_continues_the_published_sequence() {
    const std::array<std::uint8_t, 32> reference = {1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
                                                    3, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0};
    const glintfx::gltfx_xoshiro256ss state{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_xoshiro256ss_to_bytes(state) == reference, "xoshiro256** bytes");
    std::optional<glintfx::gltfx_xoshiro256ss> restored =
        glintfx::gltfx_xoshiro256ss_from_bytes(reference);
    check(restored.has_value() && *restored == state, "xoshiro256** state from the bytes");
    if (!restored.has_value()) {
        return;
    }
    const std::array<std::uint64_t, 4> published = {11520ULL, 0ULL, 1509978240ULL,
                                                    1215971899390074240ULL};
    for (const std::uint64_t value : published) {
        check(glintfx::gltfx_xoshiro256ss_next(*restored) == value,
              "published values after restore");
    }
}

void the_all_zero_bytes_are_refused() {
    const std::array<std::uint8_t, 32> zeros{};
    check(!glintfx::gltfx_xoshiro256ss_from_bytes(zeros).has_value(), "all-zero state refused");
    std::array<std::uint8_t, 32> last_bit = {};
    last_bit[31] = 0x80;
    check(glintfx::gltfx_xoshiro256ss_from_bytes(last_bit).has_value(),
          "a state with one bit set is accepted");
}

void states_compare_by_the_sequence_they_give() {
    const glintfx::gltfx_pcg32 even{7u, 108u};
    check(even == glintfx::gltfx_pcg32{7u, 109u}, "bit 0 of the increment does not count");
    check(even != glintfx::gltfx_pcg32{8u, 108u}, "a different state differs");
    check(even != glintfx::gltfx_pcg32{7u, 111u}, "a different stream differs");
    check(glintfx::gltfx_splitmix64{1u} != glintfx::gltfx_splitmix64{2u}, "splitmix64 differs");
    const glintfx::gltfx_xoshiro256ss base{{1u, 2u, 3u, 4u}};
    for (std::size_t w = 0; w < 4; ++w) {
        glintfx::gltfx_xoshiro256ss other = base;
        ++other.words[w];
        check(other != base, "xoshiro256** differs in one word");
    }
}

// The distributions work with no framework behind them.
void distributions_run_without_the_framework() {
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_xoshiro256ss xoshiro{{1u, 2u, 3u, 4u}};
    check(glintfx::gltfx_rng_u32_below(pcg, (1u << 31u) + 1u) == 1034156548u, "u32_below");
    check(glintfx::gltfx_rng_u64_below(xoshiro, (1ULL << 63u) + 1ULL) == 7236058096720714768ULL,
          "u64_below");
    check(glintfx::gltfx_rng_f32_unit(pcg) < 1.0F, "f32_unit");
    check(glintfx::gltfx_rng_f64_unit(xoshiro) < 1.0, "f64_unit");
    check(glintfx::gltfx_rng_bernoulli(pcg, 1.0F), "bernoulli");
    glintfx::gltfx_xoshiro256ss_jump(xoshiro);
    check(glintfx::gltfx_seed_derive(1477776061723855037ULL, 0u) == 1985237415132408290ULL,
          "seed_derive");
}

// RNG-DIST-COMPLETE, header only: each new function once, the values of the oracle of
// tests/rng_draw_check.hpp.
void completed_distributions_run_without_the_framework() {
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_xoshiro256ss x{{1u, 2u, 3u, 4u}};
    check(glintfx::gltfx_rng_f64_unit(pcg) == 0x1.42b8056ef68fep-1, "f64_unit on pcg32");
    check(glintfx::gltfx_rng_f32_unit(x) == 0.0F, "f32_unit on xoshiro256**");
    pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_u64_below(pcg, 6u) == 3u, "u64_below on pcg32");
    x = glintfx::gltfx_xoshiro256ss{{1u, 2u, 3u, 4u}};
    check(glintfx::gltfx_rng_u32_below(x, 2147483649u) == 1882776033u, "u32_below on xoshiro");
    x = glintfx::gltfx_xoshiro256ss{{1u, 2u, 3u, 4u}};
    check(glintfx::gltfx_rng_bernoulli(x, 0.25F), "bernoulli on xoshiro256**");
    pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_i32_between(pcg, 1, 7, glintfx::gltfx_rng_bounds::exclude_high) == 4,
          "i32_between");
    x = glintfx::gltfx_xoshiro256ss{{1u, 2u, 3u, 4u}};
    check(glintfx::gltfx_rng_i64_between(x, -5, 5) == -5, "i64_between");
    std::array<int, 10> items = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_rng_shuffle(pcg, items);
    check(items == std::array<int, 10>{0, 7, 1, 2, 9, 8, 3, 5, 4, 6}, "shuffle");
    pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_weighted_index(pcg) == std::size_t{63}, "weighted_index, no list");
    const std::array<float, 4> floats = {0.5F, 0.0F, 1.5F, 3.0F};
    x = glintfx::gltfx_xoshiro256ss{{1u, 2u, 3u, 4u}};
    check(glintfx::gltfx_rng_weighted_index(x, floats) == std::size_t{0}, "weighted_index, float");
}

} // namespace

int main() {
    completed_distributions_run_without_the_framework();
    pcg32_bytes_are_the_fixed_format();
    pcg32_restored_from_bytes_continues_the_published_sequence();
    splitmix64_bytes_are_the_fixed_format();
    xoshiro256ss_restored_from_bytes_continues_the_published_sequence();
    the_all_zero_bytes_are_refused();
    states_compare_by_the_sequence_they_give();
    distributions_run_without_the_framework();
    std::printf("rng_standalone_test: %d checks, %d failed\n", g_checked, g_failed);
    return (g_checked == 0 || g_failed != 0) ? 1 : 0;
}
