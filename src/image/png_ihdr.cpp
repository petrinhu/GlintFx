// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_ihdr.hpp"

#include <expected>

#include "image/png_be32.hpp"
#include "image/png_format.hpp"

namespace glintfx::image::detail {
namespace {

png_refusal parse_refusal(std::string_view token, std::uint64_t offset) noexcept {
    return png_refusal{png_refusal_code::parse_failure, token, offset};
}

png_refusal limit_refusal(std::string_view token, std::uint64_t offset) noexcept {
    return png_refusal{png_refusal_code::limit_exceeded, token, offset};
}

// A width or a height: 1 to 2147483647 (PNG 3 section 11.2.1). Zero and anything above are refused.
std::optional<png_refusal> check_dimension(std::uint32_t value, std::string_view token,
                                           std::uint64_t offset) noexcept {
    if (value == 0 || value > k_png_dimension_max) {
        return parse_refusal(token, offset);
    }
    return std::nullopt;
}

// The colour types of section 11.2.1: 0, 2, 3, 4 and 6.
bool colour_type_known(std::uint8_t color_type) noexcept {
    return color_type == 0 || color_type == 2 || color_type == 3 || color_type == 4 ||
           color_type == 6;
}

// Which bit depths each colour type allows (section 11.2.1 table): greyscale 1, 2, 4, 8, 16;
// truecolour 8, 16; indexed 1, 2, 4, 8; greyscale with alpha 8, 16; truecolour with alpha 8, 16.
bool depth_allowed(std::uint8_t color_type, std::uint8_t depth) noexcept {
    switch (color_type) {
    case 0:
        return depth == 1 || depth == 2 || depth == 4 || depth == 8 || depth == 16;
    case 2:
    case 4:
    case 6:
        return depth == 8 || depth == 16;
    case 3:
        return depth == 1 || depth == 2 || depth == 4 || depth == 8;
    default:
        return false;
    }
}

// The IHDR fields that are not dimensions, as the file stores them (PNG 3 section 11.2.2).
struct format_fields {
    std::uint8_t color_type;
    std::uint8_t depth;
    std::uint8_t compression;
    std::uint8_t filter;
    std::uint8_t interlace;
};

// Checked in file order: colour type, then bit depth, then compression, then filter, then
// interlace. The first refusal wins (D-WP1-0175).
std::optional<png_refusal> check_format_fields(const format_fields &fields,
                                               std::uint64_t offset) noexcept {
    if (!colour_type_known(fields.color_type)) {
        return parse_refusal("color_type", offset);
    }
    if (!depth_allowed(fields.color_type, fields.depth)) {
        return parse_refusal("bit_depth", offset);
    }
    if (fields.compression != 0) {
        return parse_refusal("compression_method", offset);
    }
    if (fields.filter != 0) {
        return parse_refusal("filter_method", offset);
    }
    if (fields.interlace > 1) {
        return parse_refusal("interlace_method", offset);
    }
    return std::nullopt;
}

} // namespace

std::expected<png_header, png_refusal> png_parse_ihdr(std::span<const std::byte> data,
                                                      std::uint64_t offset) noexcept {
    if (data.size() != k_png_ihdr_length) {
        return std::unexpected(parse_refusal("ihdr", offset));
    }
    png_header header;
    header.width = png_be32(data, 0);
    header.height = png_be32(data, 4);
    header.depth = std::to_integer<std::uint8_t>(data[8]);
    header.color_type = std::to_integer<std::uint8_t>(data[9]);
    header.interlace = std::to_integer<std::uint8_t>(data[12]);
    if (auto refusal = check_dimension(header.width, "width", offset)) {
        return std::unexpected(*refusal);
    }
    if (auto refusal = check_dimension(header.height, "height", offset)) {
        return std::unexpected(*refusal);
    }
    const format_fields fields{header.color_type, header.depth,
                               std::to_integer<std::uint8_t>(data[10]),
                               std::to_integer<std::uint8_t>(data[11]), header.interlace};
    if (auto refusal = check_format_fields(fields, offset)) {
        return std::unexpected(*refusal);
    }
    return header;
}

std::optional<png_refusal> png_check_ihdr_limits(const png_header &header,
                                                 const png_walk_options &options,
                                                 std::uint64_t offset) noexcept {
    if (header.width > options.max_width) {
        return limit_refusal("width", offset);
    }
    if (header.height > options.max_height) {
        return limit_refusal("height", offset);
    }
    const std::uint64_t pixels =
        static_cast<std::uint64_t>(header.width) * static_cast<std::uint64_t>(header.height);
    if (pixels > options.max_pixels) {
        return limit_refusal("pixels", offset);
    }
    return std::nullopt;
}

} // namespace glintfx::image::detail
