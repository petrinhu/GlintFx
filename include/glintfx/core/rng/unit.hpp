// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/rng/impl/mode.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/unit.hpp - a float or a double in [0, 1), on both generators. Part of core/rng.hpp.
//
// gltfx_rng_f32_unit takes the 24 high bits of one PCG32 output, or of one xoshiro256** output.
// gltfx_rng_f64_unit takes the 53 high bits of one xoshiro256** output, or of TWO PCG32 outputs
// joined with the first one as the high half. Neither changes an all-zero xoshiro256** state,
// which gives 0 forever. Proved by: rng_cross_generator_test.

#if defined(GLINTFX_RNG_COMPILED)
namespace glintfx {
[[nodiscard]] GLINTFX_API float gltfx_rng_f32_unit(gltfx_pcg32 &gen) noexcept;
[[nodiscard]] GLINTFX_API float gltfx_rng_f32_unit(gltfx_xoshiro256ss &gen) noexcept;
[[nodiscard]] GLINTFX_API double gltfx_rng_f64_unit(gltfx_pcg32 &gen) noexcept;
[[nodiscard]] GLINTFX_API double gltfx_rng_f64_unit(gltfx_xoshiro256ss &gen) noexcept;
} // namespace glintfx
#else
#include <glintfx/core/rng/impl/unit_body.hpp>
#endif
