// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rng/impl/mode.hpp>

// Same body gate as every core/rng body (RNG-COMPILED-FN).
#if !defined(GLINTFX_RNG_COMPILED) || defined(GLINTFX_RNG_LIBRARY_UNIT)
#include <glintfx/core/rng/impl/mul_hi64.hpp>

// core/rng/impl/lemire_body.hpp - the two loops of the draw below a bound, over any source of
// words. Written from D. Lemire, "Fast Random Integer Generation in an Interval"
// (https://arxiv.org/abs/1805.10941); nothing is copied (GL-29). A zero bound falls through: the
// low half of the product is never below zero, so no remainder is taken and the result is 0.

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif
namespace glintfx::detail {
GLINTFX_RNG_NS_BEGIN

template <typename Draw>
[[nodiscard]] std::uint32_t lemire_u32(Draw draw, std::uint32_t bound) noexcept {
    std::uint64_t product = std::uint64_t{draw()} * bound;
    auto low = static_cast<std::uint32_t>(product);
    if (low < bound) {
        // The one remainder, of the bound and never of the generator output: the rare path.
        const std::uint32_t threshold = (std::uint32_t{0} - bound) % bound;
        while (low < threshold) {
            product = std::uint64_t{draw()} * bound;
            low = static_cast<std::uint32_t>(product);
        }
    }
    return static_cast<std::uint32_t>(product >> 32u);
}

template <typename Draw>
[[nodiscard]] std::uint64_t lemire_u64(Draw draw, std::uint64_t bound) noexcept {
    std::uint64_t word = draw();
    std::uint64_t low = word * bound;
    if (low < bound) {
        const std::uint64_t threshold = (std::uint64_t{0} - bound) % bound;
        while (low < threshold) {
            word = draw();
            low = word * bound;
        }
    }
    return mul_hi64(word, bound);
}

GLINTFX_RNG_NS_END
} // namespace glintfx::detail
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
#endif // body gate (GLINTFX_RNG_LIBRARY_UNIT)
