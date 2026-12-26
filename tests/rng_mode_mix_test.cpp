// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include <glintfx/core/rng.hpp>

// rng_mode_mix_test.cpp - RNG-COMPILED-FN, mixed-mode half (GL-20, GL-40): one executable, two
// translation units. This one links glintfx (compiled mode); rng_mode_header_only.cpp is linked as
// an object (header-only mode). The test checks that both produce the published numbers from the
// same seed and that a state crosses from one mode to the other unchanged. Literals are the
// published PCG round-one vector (rng_test.cpp, rng_exports_test.cpp).

#include "rng_mode_probe.hpp"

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

const std::array<std::uint32_t, 6> k_published = {0xa15c02b7u, 0x7b47f409u, 0xba1d3330u,
                                                  0x83d2f293u, 0xbfa4784bu, 0xcbed606eu};

void header_only_and_compiled_give_the_published_numbers() {
    glintfx::gltfx_pcg32 compiled = glintfx::gltfx_pcg32_seeded(42u, 54u);
    for (unsigned i = 0; i < k_published.size(); ++i) {
        check(glintfx::gltfx_pcg32_next(compiled) == k_published[i],
              "compiled side: published value");
        check(rng_mode_probe::header_only_pcg_value(42u, i) == k_published[i],
              "header-only side: published value");
    }
}

void state_crosses_from_header_only_to_compiled() {
    // Three draws in header-only mode, then the compiled side continues from that state.
    glintfx::gltfx_pcg32 state = rng_mode_probe::header_only_pcg_after(42u, 3u);
    for (std::size_t i = 3; i < k_published.size(); ++i) {
        check(glintfx::gltfx_pcg32_next(state) == k_published[i],
              "state from header-only mode continues in compiled mode");
    }
}

void xoshiro_jump_agrees_across_modes() {
    const glintfx::gltfx_xoshiro256ss header = rng_mode_probe::header_only_xoshiro_jumped();
    glintfx::gltfx_xoshiro256ss compiled{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss_jump(compiled);
    check(header.words == compiled.words, "one jump agrees across the two modes");
}

} // namespace

int main() {
    rng_mode_probe::keep_every_header_only_copy();
    header_only_and_compiled_give_the_published_numbers();
    state_crosses_from_header_only_to_compiled();
    xoshiro_jump_agrees_across_modes();
    std::printf("rng_mode_mix_test: %d checks, %d failed\n", g_checked, g_failed);
    return (g_checked == 0 || g_failed != 0) ? 1 : 0;
}
