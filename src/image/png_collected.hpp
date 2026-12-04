// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

// image/png_collected.hpp - what the chunk walk keeps from the ancillary chunks, in the internal
// form. Each field is the value the file stores (never converted), and the public structs of
// image/png_info.hpp, png_color.hpp and png_text.hpp (commit 3) are the same fields under their
// public names. No field owns memory: every view points into the file, which the caller keeps alive
// for the call. Internal.

namespace glintfx::image::detail {

struct png_background_data {
    std::uint16_t gray = 0;
    std::uint16_t red = 0;
    std::uint16_t green = 0;
    std::uint16_t blue = 0;
    std::uint8_t palette_index = 0;
};

struct png_physical_data {
    std::uint32_t pixels_per_unit_x = 0;
    std::uint32_t pixels_per_unit_y = 0;
    std::uint8_t unit = 0;
};

struct png_cicp_data {
    std::uint8_t color_primaries = 0;
    std::uint8_t transfer_function = 0;
    std::uint8_t matrix_coefficients = 0;
    std::uint8_t video_full_range_flag = 0;
};

struct png_iccp_data {
    std::string_view profile_name{};
    std::span<const std::byte> compressed_profile{};
};

struct png_chromaticities_data {
    std::uint32_t white_point_x = 0;
    std::uint32_t white_point_y = 0;
    std::uint32_t red_x = 0;
    std::uint32_t red_y = 0;
    std::uint32_t green_x = 0;
    std::uint32_t green_y = 0;
    std::uint32_t blue_x = 0;
    std::uint32_t blue_y = 0;
};

struct png_significant_bits_data {
    std::uint8_t gray = 0;
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    std::uint8_t alpha = 0;
};

struct png_mastering_data {
    std::uint16_t red_x = 0;
    std::uint16_t red_y = 0;
    std::uint16_t green_x = 0;
    std::uint16_t green_y = 0;
    std::uint16_t blue_x = 0;
    std::uint16_t blue_y = 0;
    std::uint16_t white_point_x = 0;
    std::uint16_t white_point_y = 0;
    std::uint32_t max_luminance = 0;
    std::uint32_t min_luminance = 0;
};

struct png_light_level_data {
    std::uint32_t max_content_light_level = 0;
    std::uint32_t max_frame_average_light_level = 0;
};

// The colour chunks kept, each with its own has_ flag (false: absent or dropped).
struct png_colour_fields {
    bool has_cicp = false;
    png_cicp_data cicp{};
    bool has_iccp = false;
    png_iccp_data iccp{};
    bool has_srgb = false;
    std::uint8_t srgb_intent = 0;
    bool has_gama = false;
    std::uint32_t gamma = 0;
    bool has_chrm = false;
    png_chromaticities_data chrm{};
    bool has_sbit = false;
    png_significant_bits_data sbit{};
    bool has_mdcv = false;
    png_mastering_data mdcv{};
    bool has_clli = false;
    png_light_level_data clli{};
};

// One text chunk kept: encoding 1 tEXt, 2 zTXt, 3 iTXt, 4 compressed iTXt (the public enum's
// values).
struct png_text_item {
    std::uint8_t encoding = 1;
    std::string_view keyword{};
    std::string_view language_tag{};
    std::string_view translated_keyword{};
    std::span<const std::byte> text{};
    std::uint64_t chunk_offset = 0;
};

// Everything the walk keeps beyond the IHDR and the palette.
struct png_collected {
    bool is_animated = false;
    bool static_image_is_first_frame = false;
    std::uint32_t animation_frame_count = 0;
    // tRNS is kept for the decoder, which this version does not run; the flag is internal and has
    // no public field (image/png_info.hpp, ANCILLARY CHUNKS).
    bool has_transparency = false;
    bool has_background = false;
    png_background_data background{};
    bool has_physical_dimensions = false;
    png_physical_data physical_dimensions{};
    std::uint64_t ancillary_dropped_bad_crc = 0;
    std::uint64_t ancillary_dropped_malformed = 0;
    std::uint64_t ancillary_not_read = 0;
    png_colour_fields colour{};
};

} // namespace glintfx::image::detail
