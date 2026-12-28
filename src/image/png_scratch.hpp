// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "compression/inflate_state.hpp"

// image/png_scratch.hpp - the shape of the working memory of one decode (IMG-PNG, ordem 2.4): the
// inflate state first, aligned inside the memory, then two raw rows (the one above and the
// current), each with its filter byte. Internal to the library; nothing here allocates.

namespace glintfx::image::detail {

// Where each part of the working memory lives. `prior` and `current` are 1 + raw_row bytes each.
struct png_scratch_places {
    compression::detail::inflate_state *state = nullptr;
    std::span<std::byte> prior{};
    std::span<std::byte> current{};
};

// Bytes of working memory for rows of `raw_row_bytes` bytes (the raw row without its filter byte):
// the state, its alignment slack, and the two rows.
[[nodiscard]] std::uint64_t png_scratch_bytes(std::uint64_t raw_row_bytes) noexcept;

// Places the state and the two rows inside `scratch`, or nothing when `scratch` is shorter than
// png_scratch_bytes(raw_row_bytes). Constructs the state in place; allocates nothing.
[[nodiscard]] std::optional<png_scratch_places>
png_place_scratch(std::span<std::byte> scratch, std::uint64_t raw_row_bytes) noexcept;

} // namespace glintfx::image::detail
