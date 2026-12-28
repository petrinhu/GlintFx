// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ranges>

#include <glintfx/core/rng/below.hpp>
#include <glintfx/core/rng/impl/mode.hpp>

// core/rng/shuffle.hpp - puts a list in random order, in place, on both generators. Part of
// core/rng.hpp.
//
// Any random-access list of known size: std::vector, std::array, a C array, std::span. A constant
// list, or a type whose swap can throw, does not compile. The call is noexcept, so a list type of
// your own whose begin(), size() or iterator arithmetic throws ends the program.
// An empty list stays empty; a list of 0 or 1 items draws nothing. A list of n items makes n - 1
// draws below a bound, from the last position to the second; the width of each draw comes from the
// value of the bound (32 bits while it fits, else 64), never from std::size_t.
//
// The order of a list grows faster than a period: one PCG32 stream can reach every order only up
// to 20 items (about 33 when the stream also varies), and xoshiro256** up to 57. Proved by:
// rng_shuffle_test.

#if defined(GLINTFX_RNG_COMPILED)
#define GLINTFX_RNG_NS_BEGIN
#define GLINTFX_RNG_NS_END
#else
#define GLINTFX_RNG_NS_BEGIN inline namespace rng_header_only {
#define GLINTFX_RNG_NS_END }
#endif

namespace glintfx {
namespace detail {

template <typename Iterator>
concept rng_nothrow_swappable = std::indirectly_swappable<Iterator> && requires(Iterator it) {
    { std::ranges::iter_swap(it, it) } noexcept;
};

template <typename Items>
concept rng_shufflable =
    std::ranges::random_access_range<Items> && std::ranges::sized_range<Items> &&
    rng_nothrow_swappable<std::ranges::iterator_t<Items>>;

} // namespace detail

GLINTFX_RNG_NS_BEGIN

namespace detail_shuffle {

// Fisher-Yates from the back.
template <typename Gen, typename Items> void shuffle_items(Gen &gen, Items &items) noexcept {
    using difference = std::ranges::range_difference_t<Items>;
    const auto first = std::ranges::begin(items);
    for (auto i = static_cast<std::uint64_t>(std::ranges::size(items)); i > 1u; --i) {
        const std::uint64_t j = i <= 0xFFFFFFFFu
                                    ? gltfx_rng_u32_below(gen, static_cast<std::uint32_t>(i))
                                    : gltfx_rng_u64_below(gen, i);
        std::ranges::iter_swap(first + static_cast<difference>(i - 1u),
                               first + static_cast<difference>(j));
    }
}

} // namespace detail_shuffle

template <typename Items>
    requires detail::rng_shufflable<Items>
void gltfx_rng_shuffle(gltfx_pcg32 &gen, Items &&items) noexcept {
    detail_shuffle::shuffle_items(gen, items);
}

template <typename Items>
    requires detail::rng_shufflable<Items>
void gltfx_rng_shuffle(gltfx_xoshiro256ss &gen, Items &&items) noexcept {
    detail_shuffle::shuffle_items(gen, items);
}

GLINTFX_RNG_NS_END
} // namespace glintfx
#if defined(GLINTFX_RNG_COMPILED)
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#else
#undef GLINTFX_RNG_NS_BEGIN
#undef GLINTFX_RNG_NS_END
#endif
