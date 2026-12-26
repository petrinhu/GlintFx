// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include <glintfx/core/rng/impl/mode.hpp>
#include <glintfx/core/rng/pcg32.hpp>
#include <glintfx/core/rng/xoshiro256ss.hpp>

// core/rng/weighted_index.hpp - an index chosen by weights (a common item and a rare one), on both
// generators. Part of core/rng.hpp.
//
// AN EMPTY LIST DRAWS FROM 00 TO 99, every number with the same chance, like
// gltfx_rng_u32_below(gen, gltfx_rng_empty_list_size). So a percentage roll is one line:
//
//     auto d100 = glintfx::gltfx_rng_weighted_index(gen);
//
// Do not write an explicit {} as the second argument: it names both kinds of weight and does not
// compile. WARNING: a weight table loaded from a file that arrives empty by mistake also draws
// from 00 to 99, and that index may point outside the game's own item table. A game that loads a
// table from a file checks that it is not empty before the draw.
//
// A list with items answers NO VALUE, and draws nothing, when every weight is zero, and also:
// - integer weights: more than 2^32 items;
// - float weights: a weight that is NaN, negative or infinite (a negative zero counts as zero).
// Otherwise the item of weight w comes out with chance w / total, and weight 0 never does. With
// float weights that chance is approximate: the sum is rounded, so a tiny weight after a huge one
// may add nothing and never come out.
// Integer weights take one draw below the total (32 bits while it fits, else 64); float weights
// take one gltfx_rng_f64_unit. A compiler option that reorders or assumes away float arithmetic
// (-ffast-math, -ffinite-math-only, /fp:fast) breaks, for FLOAT weights only, both the
// same-sequence promise and the refusal of NaN and infinity; integer weights keep them. Proved by:
// rng_weighted_index_test.

namespace glintfx {

// How many equally likely indices an empty list stands for: 00 to 99.
inline constexpr std::size_t gltfx_rng_empty_list_size = 100;

} // namespace glintfx

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_FN GLINTFX_API
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_FN inline
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif

namespace glintfx {
GLINTFX_RNG_NS_BEGIN

[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_pcg32 &gen, std::span<const std::uint32_t> weights = {}) noexcept;
[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_xoshiro256ss &gen,
                         std::span<const std::uint32_t> weights = {}) noexcept;
[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_pcg32 &gen, std::span<const float> weights) noexcept;
[[nodiscard]] GLINTFX_RNG_FN std::optional<std::size_t>
gltfx_rng_weighted_index(gltfx_xoshiro256ss &gen, std::span<const float> weights) noexcept;

GLINTFX_RNG_NS_END
} // namespace glintfx
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif

#if !defined(GLINTFX_RNG_COMPILED)
#include <glintfx/core/rng/impl/weighted_index_body.hpp>
#endif
