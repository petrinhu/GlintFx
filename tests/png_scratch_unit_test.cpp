// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "compression/inflate_state.hpp"
#include "image/png_scratch.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// png_scratch_unit_test.cpp - IMG-PNG, the shape of the working memory (plan 2.4, D-WP1-0082): the
// inflate state first, aligned inside the memory, then two raw rows, and the ceiling of the state.

namespace {

using glintfx::compression::detail::inflate_state;
using glintfx::image::detail::png_place_scratch;
using glintfx::image::detail::png_scratch_bytes;

constexpr std::uint64_t k_state_ceiling = 40960;

} // namespace

// The minimum is the inflate state, its alignment slack and two raw rows, and it stays under the
// ceiling for every width the test runs.
GLINTFX_TEST(scratch_minimum_within_the_ceiling) {
    GLINTFX_CHECK(alignof(inflate_state) <= 64);
    for (const std::uint64_t raw_row : {2ULL, 3ULL, 8ULL, 9ULL, 33ULL, 1ULL << 27}) {
        const std::uint64_t bytes = png_scratch_bytes(raw_row);
        GLINTFX_CHECK(bytes ==
                      (alignof(inflate_state) - 1) + sizeof(inflate_state) + 2 * (1 + raw_row));
        GLINTFX_CHECK(bytes <= k_state_ceiling + 63 + 2 * (1 + raw_row));
    }
}

// Placed at any offset of a buffer of exactly the minimum, the state is aligned and the two rows
// fit inside the buffer.
GLINTFX_TEST(scratch_places_state_aligned_at_any_offset) {
    constexpr std::uint64_t raw_row = 40;
    // The state alone is about 40 KiB: the arena must hold the whole minimum, with the slack.
    static std::array<std::byte, 65536> arena{};
    for (std::size_t offset = 0; offset < 64; ++offset) {
        const std::span<std::byte> memory(arena.data() + offset, png_scratch_bytes(raw_row));
        GLINTFX_CHECK(offset + memory.size() <= arena.size());
        const auto places = png_place_scratch(memory, raw_row);
        GLINTFX_CHECK(places.has_value());
        const auto address = reinterpret_cast<std::uintptr_t>(places.value().state);
        GLINTFX_CHECK(address % alignof(inflate_state) == 0);
        GLINTFX_CHECK(places.value().prior.size() == 1 + raw_row);
        GLINTFX_CHECK(places.value().current.size() == 1 + raw_row);
    }
}
