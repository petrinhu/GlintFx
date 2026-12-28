// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_decode_geometry.hpp"

#include "image/png_byte_count.hpp"

namespace glintfx::image::detail {

namespace {

constexpr std::uint64_t k_rgba8_bytes = 4;

// Samples per pixel of a colour type (PNG 3, section 11.2.2 table).
std::uint64_t channels_of(std::uint8_t color_type) noexcept {
    switch (color_type) {
    case 2:
        return 3;
    case 4:
        return 2;
    case 6:
        return 4;
    default:
        return 1; // greyscale (0) and indexed (3)
    }
}

// ceil(width * channels * depth / 8), in 64 bits: a 2^31 width at 16 bits fits with room to spare.
std::uint64_t raw_row_of(const png_header &header) noexcept {
    const std::uint64_t bits =
        static_cast<std::uint64_t>(header.width) * channels_of(header.color_type) * header.depth;
    return (bits + 7) / 8;
}

std::uint64_t filter_bpp_of(const png_header &header) noexcept {
    const std::uint64_t bits = channels_of(header.color_type) * header.depth;
    return bits / 8 < 1 ? 1 : bits / 8;
}

} // namespace

std::optional<png_decode_geometry> png_geometry_of(const png_header &header,
                                                   std::uint64_t size_limit) noexcept {
    const auto pixels = png_byte_count(header.width, header.height, k_rgba8_bytes, size_limit);
    if (!pixels) {
        return std::nullopt;
    }
    png_decode_geometry geometry;
    geometry.width = header.width;
    geometry.height = header.height;
    geometry.color_type = header.color_type;
    geometry.depth = header.depth;
    geometry.raw_row_bytes = raw_row_of(header);
    geometry.filter_bytes_per_pixel = filter_bpp_of(header);
    geometry.min_bytes_per_row = static_cast<std::uint64_t>(header.width) * k_rgba8_bytes;
    geometry.min_pixels_bytes = *pixels;
    return geometry;
}

} // namespace glintfx::image::detail
