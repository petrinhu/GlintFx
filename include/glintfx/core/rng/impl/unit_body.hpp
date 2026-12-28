// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/rng/impl/mode.hpp>

// Compiled mode defines these functions only in the library's own unit, which sets
// GLINTFX_RNG_LIBRARY_UNIT. Any other unit that includes this body (the header hygiene test) gets
// nothing, so it cannot shadow the library's definitions (ODR, RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/impl/unit_from_bits.hpp>
#include <glintfx/core/rng/impl/word_draws_body.hpp>

// core/rng/impl/unit_body.hpp - the bodies of core/rng/unit.hpp.

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_FN GLINTFX_API
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_FN inline
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif
// NOLINTBEGIN(misc-definitions-in-headers) reason: one body, two modes (RNG-COMPILED-FN).
namespace glintfx {
GLINTFX_RNG_NS_BEGIN

[[nodiscard]] GLINTFX_RNG_FN float gltfx_rng_f32_unit(gltfx_pcg32 &gen) noexcept {
    return detail::unit_f32_from_bits(detail::rng_word32(gen));
}

[[nodiscard]] GLINTFX_RNG_FN float gltfx_rng_f32_unit(gltfx_xoshiro256ss &gen) noexcept {
    return detail::unit_f32_from_bits(detail::rng_word32(gen));
}

[[nodiscard]] GLINTFX_RNG_FN double gltfx_rng_f64_unit(gltfx_pcg32 &gen) noexcept {
    return detail::unit_f64_from_bits(detail::rng_word64(gen));
}

[[nodiscard]] GLINTFX_RNG_FN double gltfx_rng_f64_unit(gltfx_xoshiro256ss &gen) noexcept {
    return detail::unit_f64_from_bits(detail::rng_word64(gen));
}

GLINTFX_RNG_NS_END
} // namespace glintfx
// NOLINTEND(misc-definitions-in-headers) reason: closes the shared-body block above.
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_FN
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
#endif // body gate (GLINTFX_RNG_LIBRARY_UNIT)
