// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// rng_mode_probe.hpp - the functions that rng_mode_header_only.cpp defines in header-only mode and
// rng_mode_mix_test.cpp calls. Declared here, once, so both translation units agree on them and
// neither needs an internal-linkage definition (RNG-COMPILED-FN, GL-20, GL-40).

namespace rng_mode_probe {

glintfx::gltfx_pcg32 header_only_pcg_after(std::uint64_t seed, unsigned n);
std::uint32_t header_only_pcg_value(std::uint64_t seed, unsigned index);
glintfx::gltfx_xoshiro256ss header_only_xoshiro_jumped();
// RNG-DIST-COMPLETE: one header-only run of the completed distributions from one PCG32 state,
// which crosses back to the caller after it.
struct completed_draws {
    std::array<int, 10> permutation;
    std::int32_t between32;
    std::int64_t between64;
    std::size_t weighted;
    double unit64;
    glintfx::gltfx_pcg32 after;
};
completed_draws header_only_completed_draws(glintfx::gltfx_pcg32 start);
void keep_every_header_only_copy();

} // namespace rng_mode_probe
