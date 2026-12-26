// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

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

completed_draws header_only_completed_draws(glintfx::gltfx_pcg32 start) {
    completed_draws out{{0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, 0, 0, 0, 0.0, start};
    glintfx::gltfx_rng_shuffle(out.after, out.permutation);
    out.between32 = glintfx::gltfx_rng_i32_between(out.after, -100, 100);
    out.between64 = glintfx::gltfx_rng_i64_between(out.after, -100, 100);
    out.weighted = glintfx::gltfx_rng_weighted_index(out.after).value_or(999u);
    out.unit64 = glintfx::gltfx_rng_f64_unit(out.after);
    return out;
}

// Takes the address of every header-only copy, the guards, the unguarded bodies and the two
// shuffle instances included, so this object defines every symbol the gate counts. The casts name
// the exact signature, since the generator overloads share one name.
void keep_every_header_only_copy() {
    volatile auto p01 = &glintfx::gltfx_pcg32_next;
    (void)p01;
    volatile auto p02 = &glintfx::gltfx_pcg32_seeded;
    (void)p02;
    volatile auto p03 = &glintfx::gltfx_splitmix64_next;
    (void)p03;
    volatile auto p04 = &glintfx::gltfx_seed_derive;
    (void)p04;
    volatile auto p05 = &glintfx::gltfx_xoshiro256ss_seeded;
    (void)p05;
    volatile auto p06 = &glintfx::gltfx_xoshiro256ss_next;
    (void)p06;
    volatile auto p07 = &glintfx::gltfx_xoshiro256ss_jump;
    (void)p07;
    volatile auto p08 = &glintfx::gltfx_pcg32_to_bytes;
    (void)p08;
    volatile auto p09 = &glintfx::gltfx_pcg32_from_bytes;
    (void)p09;
    volatile auto p10 = &glintfx::gltfx_splitmix64_to_bytes;
    (void)p10;
    volatile auto p11 = &glintfx::gltfx_splitmix64_from_bytes;
    (void)p11;
    volatile auto p12 = &glintfx::gltfx_xoshiro256ss_to_bytes;
    (void)p12;
    volatile auto p13 = &glintfx::gltfx_xoshiro256ss_from_bytes;
    (void)p13;
    volatile auto p14 =
        static_cast<float (*)(glintfx::gltfx_pcg32 &) noexcept>(&glintfx::gltfx_rng_f32_unit);
    (void)p14;
    volatile auto p15 =
        static_cast<double (*)(glintfx::gltfx_pcg32 &) noexcept>(&glintfx::gltfx_rng_f64_unit);
    (void)p15;
    volatile auto p16 = static_cast<std::optional<std::size_t> (*)(
        glintfx::gltfx_pcg32 &, std::span<const std::uint32_t>) noexcept>(
        &glintfx::gltfx_rng_weighted_index);
    (void)p16;
    volatile auto p17 = static_cast<std::optional<std::size_t> (*)(
        glintfx::gltfx_pcg32 &, std::span<const float>) noexcept>(
        &glintfx::gltfx_rng_weighted_index);
    (void)p17;
    volatile auto p18 =
        static_cast<std::uint32_t (*)(glintfx::gltfx_pcg32 &, std::uint32_t) noexcept>(
            &glintfx::gltfx_rng_u32_below);
    (void)p18;
    volatile auto p19 =
        static_cast<std::uint32_t (*)(glintfx::gltfx_pcg32 &, std::uint32_t) noexcept>(
            &glintfx::detail::rng_u32_below_unguarded);
    (void)p19;
    volatile auto p20 =
        static_cast<std::uint64_t (*)(glintfx::gltfx_pcg32 &, std::uint64_t) noexcept>(
            &glintfx::gltfx_rng_u64_below);
    (void)p20;
    volatile auto p21 =
        static_cast<std::uint64_t (*)(glintfx::gltfx_pcg32 &, std::uint64_t) noexcept>(
            &glintfx::detail::rng_u64_below_unguarded);
    (void)p21;
    volatile auto p22 = static_cast<bool (*)(glintfx::gltfx_pcg32 &, float) noexcept>(
        &glintfx::gltfx_rng_bernoulli);
    (void)p22;
    volatile auto p23 = static_cast<bool (*)(glintfx::gltfx_pcg32 &, float) noexcept>(
        &glintfx::detail::rng_bernoulli_unguarded);
    (void)p23;
    volatile auto p24 = static_cast<std::int32_t (*)(
        glintfx::gltfx_pcg32 &, std::int32_t, std::int32_t, glintfx::gltfx_rng_bounds) noexcept>(
        &glintfx::gltfx_rng_i32_between);
    (void)p24;
    volatile auto p25 = static_cast<std::int32_t (*)(
        glintfx::gltfx_pcg32 &, std::int32_t, std::int32_t, glintfx::gltfx_rng_bounds) noexcept>(
        &glintfx::detail::rng_i32_between_unguarded);
    (void)p25;
    volatile auto p26 = static_cast<std::int64_t (*)(
        glintfx::gltfx_pcg32 &, std::int64_t, std::int64_t, glintfx::gltfx_rng_bounds) noexcept>(
        &glintfx::gltfx_rng_i64_between);
    (void)p26;
    volatile auto p27 = static_cast<std::int64_t (*)(
        glintfx::gltfx_pcg32 &, std::int64_t, std::int64_t, glintfx::gltfx_rng_bounds) noexcept>(
        &glintfx::detail::rng_i64_between_unguarded);
    (void)p27;
    volatile auto p28 = static_cast<void (*)(glintfx::gltfx_pcg32 &, std::span<int> &&) noexcept>(
        &glintfx::gltfx_rng_shuffle<std::span<int>>);
    (void)p28;
    volatile auto p29 = static_cast<float (*)(glintfx::gltfx_xoshiro256ss &) noexcept>(
        &glintfx::gltfx_rng_f32_unit);
    (void)p29;
    volatile auto p30 = static_cast<double (*)(glintfx::gltfx_xoshiro256ss &) noexcept>(
        &glintfx::gltfx_rng_f64_unit);
    (void)p30;
    volatile auto p31 = static_cast<std::optional<std::size_t> (*)(
        glintfx::gltfx_xoshiro256ss &, std::span<const std::uint32_t>) noexcept>(
        &glintfx::gltfx_rng_weighted_index);
    (void)p31;
    volatile auto p32 = static_cast<std::optional<std::size_t> (*)(
        glintfx::gltfx_xoshiro256ss &, std::span<const float>) noexcept>(
        &glintfx::gltfx_rng_weighted_index);
    (void)p32;
    volatile auto p33 =
        static_cast<std::uint32_t (*)(glintfx::gltfx_xoshiro256ss &, std::uint32_t) noexcept>(
            &glintfx::gltfx_rng_u32_below);
    (void)p33;
    volatile auto p34 =
        static_cast<std::uint32_t (*)(glintfx::gltfx_xoshiro256ss &, std::uint32_t) noexcept>(
            &glintfx::detail::rng_u32_below_unguarded);
    (void)p34;
    volatile auto p35 =
        static_cast<std::uint64_t (*)(glintfx::gltfx_xoshiro256ss &, std::uint64_t) noexcept>(
            &glintfx::gltfx_rng_u64_below);
    (void)p35;
    volatile auto p36 =
        static_cast<std::uint64_t (*)(glintfx::gltfx_xoshiro256ss &, std::uint64_t) noexcept>(
            &glintfx::detail::rng_u64_below_unguarded);
    (void)p36;
    volatile auto p37 = static_cast<bool (*)(glintfx::gltfx_xoshiro256ss &, float) noexcept>(
        &glintfx::gltfx_rng_bernoulli);
    (void)p37;
    volatile auto p38 = static_cast<bool (*)(glintfx::gltfx_xoshiro256ss &, float) noexcept>(
        &glintfx::detail::rng_bernoulli_unguarded);
    (void)p38;
    volatile auto p39 =
        static_cast<std::int32_t (*)(glintfx::gltfx_xoshiro256ss &, std::int32_t, std::int32_t,
                                     glintfx::gltfx_rng_bounds) noexcept>(
            &glintfx::gltfx_rng_i32_between);
    (void)p39;
    volatile auto p40 =
        static_cast<std::int32_t (*)(glintfx::gltfx_xoshiro256ss &, std::int32_t, std::int32_t,
                                     glintfx::gltfx_rng_bounds) noexcept>(
            &glintfx::detail::rng_i32_between_unguarded);
    (void)p40;
    volatile auto p41 =
        static_cast<std::int64_t (*)(glintfx::gltfx_xoshiro256ss &, std::int64_t, std::int64_t,
                                     glintfx::gltfx_rng_bounds) noexcept>(
            &glintfx::gltfx_rng_i64_between);
    (void)p41;
    volatile auto p42 =
        static_cast<std::int64_t (*)(glintfx::gltfx_xoshiro256ss &, std::int64_t, std::int64_t,
                                     glintfx::gltfx_rng_bounds) noexcept>(
            &glintfx::detail::rng_i64_between_unguarded);
    (void)p42;
    volatile auto p43 =
        static_cast<void (*)(glintfx::gltfx_xoshiro256ss &, std::span<int> &&) noexcept>(
            &glintfx::gltfx_rng_shuffle<std::span<int>>);
    (void)p43;
}

} // namespace rng_mode_probe
