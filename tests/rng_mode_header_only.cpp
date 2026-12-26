// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <glintfx/core/rng.hpp>

#include "rng_mode_probe.hpp"

// rng_mode_header_only.cpp - RNG-COMPILED-FN, header-only half (GL-20, GL-40). This translation
// unit is built WITHOUT the library and without GLINTFX_RNG_COMPILED: it sees only include/, so
// every generator function is its own header-only copy. The mix test (rng_mode_mix_test.cpp) links
// it next to the compiled library and checks that the two spellings share one state and never
// collide. rng_export_symbols_test checks the symbols of the executable that links this object.

namespace rng_mode_probe {

glintfx::gltfx_pcg32 header_only_pcg_after(std::uint64_t seed, unsigned n) {
    glintfx::gltfx_pcg32 gen = glintfx::gltfx_pcg32_seeded(seed, 54u);
    for (unsigned i = 0; i < n; ++i) {
        (void)glintfx::gltfx_pcg32_next(gen);
    }
    return gen;
}

std::uint32_t header_only_pcg_value(std::uint64_t seed, unsigned index) {
    glintfx::gltfx_pcg32 gen = glintfx::gltfx_pcg32_seeded(seed, 54u);
    std::uint32_t value = 0u;
    for (unsigned i = 0; i <= index; ++i) {
        value = glintfx::gltfx_pcg32_next(gen);
    }
    return value;
}

glintfx::gltfx_xoshiro256ss header_only_xoshiro_jumped() {
    glintfx::gltfx_xoshiro256ss gen{{1ULL, 2ULL, 3ULL, 4ULL}};
    glintfx::gltfx_xoshiro256ss_jump(gen);
    return gen;
}

// Takes the address of every public header-only copy, so this object defines all of them.
void keep_every_header_only_copy() {
    volatile auto p01 = &glintfx::gltfx_pcg32_next;
    volatile auto p02 = &glintfx::gltfx_pcg32_seeded;
    volatile auto p03 = &glintfx::gltfx_splitmix64_next;
    volatile auto p04 = &glintfx::gltfx_seed_derive;
    volatile auto p05 = &glintfx::gltfx_xoshiro256ss_seeded;
    volatile auto p06 = &glintfx::gltfx_xoshiro256ss_next;
    volatile auto p07 = &glintfx::gltfx_xoshiro256ss_jump;
    volatile auto p08 = &glintfx::gltfx_rng_f32_unit;
    volatile auto p09 = &glintfx::gltfx_rng_f64_unit;
    volatile auto p10 = &glintfx::gltfx_pcg32_to_bytes;
    volatile auto p11 = &glintfx::gltfx_pcg32_from_bytes;
    volatile auto p12 = &glintfx::gltfx_splitmix64_to_bytes;
    volatile auto p13 = &glintfx::gltfx_splitmix64_from_bytes;
    volatile auto p14 = &glintfx::gltfx_xoshiro256ss_to_bytes;
    volatile auto p15 = &glintfx::gltfx_xoshiro256ss_from_bytes;
    volatile auto p16 = &glintfx::gltfx_rng_u32_below;
    volatile auto p17 = &glintfx::gltfx_rng_u64_below;
    volatile auto p18 = &glintfx::gltfx_rng_bernoulli;
    (void)p01;
    (void)p02;
    (void)p03;
    (void)p04;
    (void)p05;
    (void)p06;
    (void)p07;
    (void)p08;
    (void)p09;
    (void)p10;
    (void)p11;
    (void)p12;
    (void)p13;
    (void)p14;
    (void)p15;
    (void)p16;
    (void)p17;
    (void)p18;
    // The three unguarded bodies are reached only through the guards at -O2; take their addresses
    // too, so this object defines every header-only symbol the gate counts (RNG-COMPILED-FN, 21 of
    // 21).
    volatile auto p19 = &glintfx::detail::rng_u32_below_unguarded;
    volatile auto p20 = &glintfx::detail::rng_u64_below_unguarded;
    volatile auto p21 = &glintfx::detail::rng_bernoulli_unguarded;
    (void)p19;
    (void)p20;
    (void)p21;
}

} // namespace rng_mode_probe
