// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// image/png_unfilter.hpp - reverses the filter of one PNG row in place (PNG 3, section 9.2).
// Internal to the library; the decode loop of image/png_decode.hpp calls it once per row.

namespace glintfx::image::detail {

// Reverses `filter` (0 to 4) over `row`, the raw bytes of the row without its filter byte, using
// `prior`, the reconstructed row above it (all zero for the first row). Returns false, and leaves
// `row` as it was, when the filter type is above 4.
[[nodiscard]] bool png_unfilter_row(std::uint8_t filter, std::size_t bytes_per_pixel,
                                    std::span<std::byte> row,
                                    std::span<const std::byte> prior) noexcept;

} // namespace glintfx::image::detail
