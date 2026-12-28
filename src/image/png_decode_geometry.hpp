// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "image/png_ihdr.hpp"

// image/png_decode_geometry.hpp - the sizes of one decode, from the IHDR alone (IMG-PNG, ordem
// 2.2 and 2.4): the rgba8 row, the raw row of the file, the filter's bytes per pixel, and the
// minimum memory of the pixels and of the working memory. Internal to the library.

namespace glintfx::image::detail {

struct png_decode_geometry {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint8_t color_type = 0;
    std::uint8_t depth = 0;
    // Bytes of one raw row of the file, without its filter byte: ceil(width * channels * depth /
    // 8).
    std::uint64_t raw_row_bytes = 0;
    // Bytes per pixel for the filter, at least 1 (PNG 3, section 9.2).
    std::uint64_t filter_bytes_per_pixel = 1;
    // Bytes of one rgba8 row: width * 4.
    std::uint64_t min_bytes_per_row = 0;
    // Bytes of the pixels at that row length: height * min_bytes_per_row.
    std::uint64_t min_pixels_bytes = 0;
};

// The geometry of `header`, or nothing when a count does not fit std::size_t (which the caller
// refuses as limit_exceeded "pixels"). `size_limit` is the largest std::size_t of this build.
[[nodiscard]] std::optional<png_decode_geometry> png_geometry_of(const png_header &header,
                                                                 std::uint64_t size_limit) noexcept;

} // namespace glintfx::image::detail
