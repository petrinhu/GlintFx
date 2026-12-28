// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "glintfx/image/png_info.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/test_registry.hpp"

// png_info_test.cpp - IMG-PNG-CHUNKS, the public information struct (image/png_info.hpp). The
// expected numbers are written here from the spec and from the layout the plan derived by hand
// (C.1), never read from the struct. The layout is checked at run time with offsetof and sizeof, so
// a drift fails one line instead of the build.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_builder_ihdr_data;
using glintfx::test_support::png_builder_put_be32;
using glintfx::test_support::png_builder_signature;
using glintfx::test_support::png_bytes;

png_bytes ihdr_file(std::uint32_t width, std::uint32_t height, std::uint8_t depth,
                    std::uint8_t color) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(width, height, depth, color));
    return file;
}

void close_file(png_bytes &file) {
    png_builder_append_chunk(file, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(file, "IEND", {});
}

png_bytes be32(std::uint32_t value) {
    png_bytes out;
    png_builder_put_be32(out, value);
    return out;
}

png_bytes actl(std::uint32_t frames) {
    auto out = be32(frames);
    png_builder_put_be32(out, 0);
    return out;
}

// The 26-byte fcTL: sequence, width, height, x, y, delay (4 bytes), dispose, blend.
png_bytes fctl(std::uint32_t sequence, std::uint32_t width, std::uint32_t height) {
    auto out = be32(sequence);
    for (const std::uint32_t value : {width, height, 0U, 0U}) {
        png_builder_put_be32(out, value);
    }
    for (const std::uint8_t byte : {std::uint8_t{0}, std::uint8_t{10}, std::uint8_t{0},
                                    std::uint8_t{100}, std::uint8_t{0}, std::uint8_t{0}}) {
        out.push_back(std::byte{byte});
    }
    return out;
}

} // namespace

// P-51: the enumerators are the bytes the file stores (PNG 3 section 11.2.1 and 11.3.4.3).
GLINTFX_TEST(enum_values_are_the_stored_bytes) {
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(image::gltfx_png_color_type::gray), std::uint8_t{0});
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(image::gltfx_png_color_type::rgb), std::uint8_t{2});
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(image::gltfx_png_color_type::indexed),
                     std::uint8_t{3});
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(image::gltfx_png_color_type::gray_alpha),
                     std::uint8_t{4});
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(image::gltfx_png_color_type::rgba), std::uint8_t{6});
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(image::gltfx_png_interlace::adam7), std::uint8_t{1});
    GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(image::gltfx_png_physical_unit::metre),
                     std::uint8_t{1});
}

// P-52: the layout of gltfx_png_info, field by field, with the numbers derived by hand (C.1).
GLINTFX_TEST(info_layout_pinned_field_by_field) {
    using info = image::gltfx_png_info;
    GLINTFX_CHECK_EQ(offsetof(info, width), std::size_t{0});
    GLINTFX_CHECK_EQ(offsetof(info, height), std::size_t{4});
    GLINTFX_CHECK_EQ(offsetof(info, bit_depth), std::size_t{8});
    GLINTFX_CHECK_EQ(offsetof(info, color_type), std::size_t{9});
    GLINTFX_CHECK_EQ(offsetof(info, interlace), std::size_t{10});
    GLINTFX_CHECK_EQ(offsetof(info, is_animated), std::size_t{11});
    GLINTFX_CHECK_EQ(offsetof(info, static_image_is_first_frame), std::size_t{12});
    GLINTFX_CHECK_EQ(offsetof(info, animation_frame_count), std::size_t{16});
    GLINTFX_CHECK_EQ(offsetof(info, has_background), std::size_t{20});
    GLINTFX_CHECK_EQ(offsetof(info, background), std::size_t{22});
    GLINTFX_CHECK_EQ(offsetof(info, has_physical_dimensions), std::size_t{32});
    GLINTFX_CHECK_EQ(offsetof(info, physical_dimensions), std::size_t{36});
    GLINTFX_CHECK_EQ(offsetof(info, ancillary_dropped_bad_crc), std::size_t{48});
    GLINTFX_CHECK_EQ(offsetof(info, ancillary_dropped_malformed), std::size_t{56});
    GLINTFX_CHECK_EQ(offsetof(info, ancillary_not_read), std::size_t{64});
    GLINTFX_CHECK_EQ(sizeof(info), std::size_t{72});
    GLINTFX_CHECK_EQ(sizeof(image::gltfx_png_background), std::size_t{10});
    GLINTFX_CHECK_EQ(sizeof(image::gltfx_png_physical_dimensions), std::size_t{12});
}

// P-53: the fields read back are the ones the IHDR was built with.
GLINTFX_TEST(info_fields_match_the_generator) {
    const auto file = ihdr_file(3, 2, 8, 2);
    auto file_with_data = file;
    close_file(file_with_data);
    const auto result = image::gltfx_png_read_info(file_with_data);
    GLINTFX_CHECK(result.has_value());
    if (!result.has_value()) {
        return;
    }
    const auto &info = result.value();
    GLINTFX_CHECK_EQ(info.width, 3U);
    GLINTFX_CHECK_EQ(info.height, 2U);
    GLINTFX_CHECK_EQ(info.bit_depth, std::uint8_t{8});
    GLINTFX_CHECK(info.color_type == image::gltfx_png_color_type::rgb);
    GLINTFX_CHECK(info.interlace == image::gltfx_png_interlace::none);
    GLINTFX_CHECK(!info.is_animated);
    GLINTFX_CHECK_EQ(info.ancillary_dropped_bad_crc, std::uint64_t{0});
}

// P-54: an APNG with fcTL before the IDAT makes the image the first frame; one with fcTL and fdAT
// after it is animated, and its frames are counted as not read.
GLINTFX_TEST(apng_flags_and_frame_count) {
    auto before = png_builder_signature();
    png_builder_append_chunk(before, "IHDR", png_builder_ihdr_data(2, 2, 8, 2));
    png_builder_append_chunk(before, "acTL", actl(2));
    png_builder_append_chunk(before, "fcTL", fctl(0, 2, 2));
    close_file(before);
    const auto first = image::gltfx_png_read_info(before);
    GLINTFX_CHECK(first.has_value());
    if (first.has_value()) {
        GLINTFX_CHECK(first.value().is_animated);
        GLINTFX_CHECK(first.value().static_image_is_first_frame);
        GLINTFX_CHECK_EQ(first.value().animation_frame_count, 2U);
    }

    auto after = png_builder_signature();
    png_builder_append_chunk(after, "IHDR", png_builder_ihdr_data(2, 2, 8, 2));
    png_builder_append_chunk(after, "acTL", actl(2));
    png_builder_append_chunk(after, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(after, "fcTL", fctl(1, 2, 2));
    png_builder_append_chunk(after, "fdAT", png_bytes(8, std::byte{0}));
    png_builder_append_chunk(after, "IEND", {});
    const auto later = image::gltfx_png_read_info(after);
    GLINTFX_CHECK(later.has_value());
    if (later.has_value()) {
        GLINTFX_CHECK(later.value().is_animated);
        GLINTFX_CHECK(!later.value().static_image_is_first_frame);
        GLINTFX_CHECK_EQ(later.value().ancillary_not_read, std::uint64_t{2});
    }
}

// P-78: pHYs in both units, read back as stored, with the unit as the enumerator.
GLINTFX_TEST(phys_in_both_units) {
    for (const std::uint8_t unit : {std::uint8_t{0}, std::uint8_t{1}}) {
        auto file = ihdr_file(1, 1, 8, 2);
        png_bytes phys = be32(2835);
        png_builder_put_be32(phys, 1000);
        phys.push_back(std::byte{unit});
        png_builder_append_chunk(file, "pHYs", phys);
        close_file(file);
        const auto result = image::gltfx_png_read_info(file);
        GLINTFX_CHECK(result.has_value());
        if (!result.has_value()) {
            continue;
        }
        GLINTFX_CHECK(result.value().has_physical_dimensions);
        GLINTFX_CHECK_EQ(result.value().physical_dimensions.pixels_per_unit_x, 2835U);
        GLINTFX_CHECK_EQ(result.value().physical_dimensions.pixels_per_unit_y, 1000U);
        GLINTFX_CHECK(static_cast<std::uint8_t>(result.value().physical_dimensions.unit) == unit);
    }
}

// P-79: bKGD in each colour type, its samples masked to the bit depth (PNG 3 section 11.3.4.1).
GLINTFX_TEST(bkgd_in_each_colour_type) {
    auto grey = ihdr_file(1, 4, 4, 0);
    png_builder_append_chunk(grey, "bKGD",
                             std::array<std::byte, 2>{std::byte{0x00}, std::byte{0xFF}});
    close_file(grey);
    const auto grey_result = image::gltfx_png_read_info(grey);
    GLINTFX_CHECK(grey_result.has_value());
    if (grey_result.has_value()) {
        GLINTFX_CHECK(grey_result.value().has_background);
        GLINTFX_CHECK_EQ(grey_result.value().background.gray, std::uint16_t{0x000F});
    }

    auto rgb = ihdr_file(1, 1, 8, 2);
    png_builder_append_chunk(rgb, "bKGD",
                             std::array<std::byte, 6>{std::byte{0}, std::byte{1}, std::byte{0},
                                                      std::byte{2}, std::byte{0}, std::byte{3}});
    close_file(rgb);
    const auto rgb_result = image::gltfx_png_read_info(rgb);
    GLINTFX_CHECK(rgb_result.has_value());
    if (rgb_result.has_value()) {
        GLINTFX_CHECK_EQ(rgb_result.value().background.red, std::uint16_t{1});
        GLINTFX_CHECK_EQ(rgb_result.value().background.green, std::uint16_t{2});
        GLINTFX_CHECK_EQ(rgb_result.value().background.blue, std::uint16_t{3});
    }

    auto indexed = ihdr_file(1, 1, 8, 3);
    png_builder_append_chunk(indexed, "PLTE", png_bytes(std::size_t{2} * 3, std::byte{0}));
    png_builder_append_chunk(indexed, "bKGD", std::array<std::byte, 1>{std::byte{1}});
    close_file(indexed);
    const auto indexed_result = image::gltfx_png_read_info(indexed);
    GLINTFX_CHECK(indexed_result.has_value());
    if (indexed_result.has_value()) {
        GLINTFX_CHECK_EQ(indexed_result.value().background.palette_index, std::uint8_t{1});
    }
}
