// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/rng.hpp>

#include "harness/check.hpp"

// rng_draw_check.hpp - RNG-DIST-COMPLETE: what the tests of the distributions share. The expected
// values of every test that includes it are copied from an independent Python oracle written from
// the text of the plan, never from this C++:
//   oracle sha256:      bd13d08b3bffe13bef048ae05566e63b31c7c829eeeb01337b6c6794dd67b7df
//   values file sha256: d3950519b08788a078dd81811075b2df6b76f1bb7b90aeff85f6bad6ef19da7b

namespace rng_test_support {

inline glintfx::gltfx_pcg32 pcg_42_54() { return glintfx::gltfx_pcg32_seeded(42u, 54u); }

inline glintfx::gltfx_xoshiro256ss xoshiro_1234() {
    return glintfx::gltfx_xoshiro256ss{{1u, 2u, 3u, 4u}};
}

inline glintfx::gltfx_xoshiro256ss xoshiro_zero() { return glintfx::gltfx_xoshiro256ss{}; }

// Draws `count` values with draw(gen) and compares each one and the state left behind.
template <typename Gen, typename Draw, typename Value, std::size_t N>
void check_draws(Gen gen, Draw draw, const std::array<Value, N> &expected, const Gen &after) {
    for (std::size_t i = 0; i < N; ++i) {
        GLINTFX_CHECK_EQ(draw(gen), expected[i]);
    }
    GLINTFX_CHECK(gen == after);
}

} // namespace rng_test_support
