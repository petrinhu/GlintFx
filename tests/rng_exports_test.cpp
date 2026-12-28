// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>

#include <glintfx/core/rng.hpp>

// rng_exports_test.cpp - RNG-COMPILED-FN (GL-20, GL-40): every public function of
// core/rng.hpp, called through the library (this target links glintfx). Every expected value is a
// literal fixed by hand or copied from the published vectors and the oracle of rng_test.cpp and
// rng_standalone_test.cpp; none is computed by the header under test. The symbol gate that proves
// the functions are really in the library is rng_export_symbols_test (tools/check_rng_exports.py).
// The two float draws take no literal (only the range is claimed for them).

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

void pcg32_published_round_one() {
    glintfx::gltfx_pcg32 gen = glintfx::gltfx_pcg32_seeded(42u, 54u);
    const std::array<std::uint32_t, 6> published = {0xa15c02b7u, 0x7b47f409u, 0xba1d3330u,
                                                    0x83d2f293u, 0xbfa4784bu, 0xcbed606eu};
    for (const std::uint32_t value : published) {
        check(glintfx::gltfx_pcg32_next(gen) == value, "pcg32 published round one");
    }
}

void splitmix64_published_values() {
    glintfx::gltfx_splitmix64 gen{1477776061723855037ULL};
    check(glintfx::gltfx_splitmix64_next(gen) == 1985237415132408290ULL, "splitmix64 next");
    check(glintfx::gltfx_seed_derive(1477776061723855037ULL, 0u) == 1985237415132408290ULL,
          "seed_derive child 0");
}

void xoshiro256ss_seeded_and_next() {
    const glintfx::gltfx_xoshiro256ss gen = glintfx::gltfx_xoshiro256ss_seeded(42u);
    const std::array<std::uint64_t, 4> state = {0xbdd732262feb6e95ULL, 0x28efe333b266f103ULL,
                                                0x47526757130f9f52ULL, 0x581ce1ff0e4ae394ULL};
    check(gen.words == state, "xoshiro256** seeded state");
    glintfx::gltfx_xoshiro256ss run = gen;
    const std::array<std::uint64_t, 4> outputs = {1546998764402558742ULL, 6990951692964543102ULL,
                                                  12544586762248559009ULL, 17057574109182124193ULL};
    for (const std::uint64_t value : outputs) {
        check(glintfx::gltfx_xoshiro256ss_next(run) == value, "xoshiro256** next");
    }
}

void xoshiro256ss_jump_literal() {
    glintfx::gltfx_xoshiro256ss gen{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss_jump(gen);
    const std::array<std::uint64_t, 4> jump1 = {0x8c7a153956b5f3d1ULL, 0x701f1a713401d85eULL,
                                                0x6527f66a65469085ULL, 0x8386b786c4408050ULL};
    check(gen.words == jump1, "xoshiro256** one jump from {1,2,3,4}");
}

void pcg32_bytes_literal() {
    const glintfx::gltfx_pcg32 state{0x0102030405060708ULL, 0x1112131415161719ULL};
    const std::array<std::uint8_t, 16> reference = {0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
                                                    0x19, 0x17, 0x16, 0x15, 0x14, 0x13, 0x12, 0x11};
    check(glintfx::gltfx_pcg32_to_bytes(state) == reference, "pcg32_to_bytes literal");
    check(glintfx::gltfx_pcg32_from_bytes(reference) == state, "pcg32_from_bytes literal");
}

void splitmix64_bytes_literal() {
    const std::array<std::uint8_t, 8> reference = {0xbd, 0x48, 0xa0, 0xa0, 0x7f, 0x1d, 0x82, 0x14};
    check(glintfx::gltfx_splitmix64_to_bytes(glintfx::gltfx_splitmix64{1477776061723855037ULL}) ==
              reference,
          "splitmix64_to_bytes literal");
    check(glintfx::gltfx_splitmix64_from_bytes(reference) ==
              glintfx::gltfx_splitmix64{1477776061723855037ULL},
          "splitmix64_from_bytes literal");
}

void xoshiro256ss_bytes_literal() {
    const std::array<std::uint8_t, 32> reference = {1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
                                                    3, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0};
    const glintfx::gltfx_xoshiro256ss state{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_xoshiro256ss_to_bytes(state) == reference, "xoshiro_to_bytes literal");
    const std::optional<glintfx::gltfx_xoshiro256ss> back =
        glintfx::gltfx_xoshiro256ss_from_bytes(reference);
    check(back.has_value() && *back == state, "xoshiro_from_bytes literal");
    const std::array<std::uint8_t, 32> zeros{};
    check(!glintfx::gltfx_xoshiro256ss_from_bytes(zeros).has_value(), "all-zero refused");
}

void float_draws_stay_in_range() {
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_xoshiro256ss xoshiro{{1ULL, 2ULL, 3ULL, 4ULL}};
    const float unit_f = glintfx::gltfx_rng_f32_unit(pcg);
    const double unit_d = glintfx::gltfx_rng_f64_unit(xoshiro);
    check(unit_f >= 0.0F && unit_f < 1.0F, "f32_unit in [0, 1)");
    check(unit_d >= 0.0 && unit_d < 1.0, "f64_unit in [0, 1)");
}

// One literal per function exported by RNG-DIST-COMPLETE, the values of the oracle of
// rng_draw_check.hpp; the guards reach the unguarded symbols.
void crossed_draws_literal() {
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_xoshiro256ss x{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_rng_f64_unit(pcg) == 0x1.42b8056ef68fep-1, "f64_unit on pcg32");
    check(glintfx::gltfx_rng_f32_unit(x) == 0.0F, "f32_unit on xoshiro256**");
    pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_u64_below(pcg, 6u) == 3u, "u64_below on pcg32");
    x = glintfx::gltfx_xoshiro256ss{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_rng_u32_below(x, 2147483649u) == 1882776033u, "u32_below on xoshiro");
    x = glintfx::gltfx_xoshiro256ss{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_rng_bernoulli(x, 0.25F), "bernoulli on xoshiro256**");
}

void between_literal() {
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_i32_between(pcg, -5, 5) == 1, "i32_between on pcg32");
    pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_i64_between(pcg, -5, 5) == 1, "i64_between on pcg32");
    glintfx::gltfx_xoshiro256ss x{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_rng_i32_between(x, -5, 5) == -5, "i32_between on xoshiro256**");
    x = glintfx::gltfx_xoshiro256ss{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_rng_i64_between(x, -5, 5) == -5, "i64_between on xoshiro256**");
}

void weighted_index_literal() {
    const std::array<std::uint32_t, 4> integers = {1u, 0u, 3u, 6u};
    const std::array<float, 4> floats = {0.5F, 0.0F, 1.5F, 3.0F};
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_weighted_index(pcg, integers) == std::size_t{3}, "pcg32, integers");
    pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    check(glintfx::gltfx_rng_weighted_index(pcg, floats) == std::size_t{3}, "pcg32, floats");
    glintfx::gltfx_xoshiro256ss x{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_rng_weighted_index(x, integers) == std::size_t{0}, "xoshiro, integers");
    x = glintfx::gltfx_xoshiro256ss{{1ULL, 2ULL, 3ULL, 4ULL}};
    check(glintfx::gltfx_rng_weighted_index(x, floats) == std::size_t{0}, "xoshiro, floats");
}

} // namespace

int main() {
    crossed_draws_literal();
    between_literal();
    weighted_index_literal();
    pcg32_published_round_one();
    splitmix64_published_values();
    xoshiro256ss_seeded_and_next();
    xoshiro256ss_jump_literal();
    pcg32_bytes_literal();
    splitmix64_bytes_literal();
    xoshiro256ss_bytes_literal();
    float_draws_stay_in_range();
    std::printf("rng_exports_test: %d checks, %d failed\n", g_checked, g_failed);
    return (g_checked == 0 || g_failed != 0) ? 1 : 0;
}
