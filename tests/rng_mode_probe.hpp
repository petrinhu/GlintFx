// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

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
void keep_every_header_only_copy();

} // namespace rng_mode_probe
