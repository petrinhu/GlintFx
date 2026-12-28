// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// core/rng/bounds.hpp - which ends of the interval gltfx_rng_i32_between and
// gltfx_rng_i64_between can return. Part of core/rng.hpp.

namespace glintfx {

// The numbers 0 to 3 are part of the contract: a game may store them in a save or
// in a data file.
enum class gltfx_rng_bounds : std::uint8_t {
    include_both = 0,
    exclude_high = 1,
    exclude_low = 2,
    exclude_both = 3
};

} // namespace glintfx
