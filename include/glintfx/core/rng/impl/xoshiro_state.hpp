// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstdint>

// core/rng/impl/xoshiro_state.hpp - the state of xoshiro256** and the one atom that puts its four
// words together. Part of core/rng.hpp.

namespace glintfx {

// xoshiro256** state: four 64-bit words in the order w0..w3. The words are the
// layout; a saved state copies them. The all-zero state is not a legal
// xoshiro256** state (its output is 0 forever); the public seeder never
// produces it, and gltfx_xoshiro256ss_from_bytes refuses it.
struct gltfx_xoshiro256ss {
    std::array<std::uint64_t, 4> words;

    [[nodiscard]] friend bool operator==(const gltfx_xoshiro256ss &,
                                         const gltfx_xoshiro256ss &) noexcept = default;
};

static_assert(sizeof(gltfx_xoshiro256ss) == 4 * sizeof(std::uint64_t),
              "gltfx_xoshiro256ss's size is part of the binary interface: changing it breaks "
              "programs built against an earlier release");
static_assert(alignof(gltfx_xoshiro256ss) == alignof(std::uint64_t),
              "gltfx_xoshiro256ss's alignment is part of the binary interface: changing it breaks "
              "programs built against an earlier release");

namespace detail {

// Builds a state from four words in the order w0..w3. If all four are zero, the
// last word is forced to 1. Otherwise the words are kept exactly as given.
// Total: no input makes it fail.
[[nodiscard]] inline gltfx_xoshiro256ss xoshiro_state_from_words(std::uint64_t w0, std::uint64_t w1,
                                                                 std::uint64_t w2,
                                                                 std::uint64_t w3) noexcept {
    const bool all_zero = (w0 | w1 | w2 | w3) == 0u;
    return gltfx_xoshiro256ss{{w0, w1, w2, all_zero ? std::uint64_t{1} : w3}};
}

} // namespace detail

} // namespace glintfx
