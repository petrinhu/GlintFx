// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <optional>

#include "image/png_chunk_type.hpp"
#include "image/png_refusal.hpp"
#include "image/png_walk_state.hpp"

// image/png_order.hpp - where a chunk may sit (PNG 3 section 5.6), read against the walk's state:
// the first chunk is IHDR (D-WP1-0173: an optional block before IHDR refuses too), IHDR and PLTE
// come once, PLTE comes before the first IDAT, and a run of IDAT chunks is not split by another
// chunk. Internal to the library.

namespace glintfx::image::detail {

// Refused "chunk_order" at `offset` when `type` is out of place; empty when it may come here.
[[nodiscard]] std::optional<png_refusal> png_check_order(const png_walk_state &state,
                                                         const png_chunk_type &type,
                                                         std::uint64_t offset) noexcept;

// Records an accepted chunk in the state: the flags that the order rules and the IEND check read.
void png_record_chunk(png_walk_state &state, const png_chunk_type &type) noexcept;

} // namespace glintfx::image::detail
