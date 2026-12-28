// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>
#include <utility>

#include "image/png_ihdr.hpp"
#include "image/png_refusal.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/test_registry.hpp"

// png_ihdr_test.cpp - IMG-PNG-CHUNKS, the IHDR rules (image/png_info.hpp, THE CHUNK WALK, and PNG 3
// section 11.2.1). Expected values are literal and written here: the 15 colour type and bit depth
// pairs of the section 11.2.1 table, and the order of the fields as the walk names them (decision
// D-WP1-0175, leader, 04/12: the first field in the file wins).

namespace {

using glintfx::image::detail::png_parse_ihdr;
using glintfx::image::detail::png_refusal_code;
using glintfx::test_support::png_builder_ihdr_data;
using glintfx::test_support::png_bytes;

// The IHDR data sits at byte 8 of the file: the offset of every ficha of the IHDR (Apendice B,
// "IHDR (8)").
constexpr std::uint64_t k_ihdr_offset = 8;

struct fields {
    std::uint32_t width = 1;
    std::uint32_t height = 1;
    std::uint8_t depth = 8;
    std::uint8_t color = 2;
    std::uint8_t compression = 0;
    std::uint8_t filter = 0;
    std::uint8_t interlace = 0;
};

png_bytes ihdr_of(const fields &f) {
    return png_builder_ihdr_data(f.width, f.height, f.depth, f.color, f.interlace, f.compression,
                                 f.filter);
}

// Runs the IHDR parser and checks the refusal: code, ficha and byte_offset (R3).
void check_ihdr_refused(const png_bytes &data, std::string_view token) {
    const auto result = png_parse_ihdr(std::span<const std::byte>(data), k_ihdr_offset);
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().code == png_refusal_code::parse_failure);
    GLINTFX_CHECK(result.error().token == token);
    GLINTFX_CHECK(result.error().offset == k_ihdr_offset);
}

// A (colour type, bit depth) pair of the table. A plain aggregate, not std::pair: the MSVC
// standard library's pair constructor template converts its int arguments to uint8_t inside the
// library header (warning C4244, treated as error under /W4 /WX), while aggregate initialisation
// with constant expressions that fit the member type is checked by the compiler at the call site.
struct colour_depth_pair {
    std::uint8_t color;
    std::uint8_t depth;
};

bool pair_is_allowed(std::uint8_t color, std::uint8_t depth) {
    // PNG 3 section 11.2.1: greyscale 1, 2, 4, 8, 16; truecolour 8, 16; indexed 1, 2, 4, 8;
    // greyscale with alpha 8, 16; truecolour with alpha 8, 16. Exactly 15 pairs.
    constexpr std::array<colour_depth_pair, 15> allowed{{
        {0, 1},
        {0, 2},
        {0, 4},
        {0, 8},
        {0, 16},
        {2, 8},
        {2, 16},
        {3, 1},
        {3, 2},
        {3, 4},
        {3, 8},
        {4, 8},
        {4, 16},
        {6, 8},
        {6, 16},
    }};
    for (const auto &[c, d] : allowed) {
        if (c == color && d == depth) {
            return true;
        }
    }
    return false;
}

} // namespace

// B-10 and B-11 over all 65536 pairs of byte values: exactly the 15 pairs of section 11.2.1 pass; a
// colour type outside {0, 2, 3, 4, 6} is refused as color_type whatever the depth; a valid colour
// type with a depth it does not allow is refused as bit_depth.
GLINTFX_TEST(every_colour_type_and_bit_depth_pair) {
    std::size_t accepted = 0;
    for (std::uint32_t color = 0; color <= 255; ++color) {
        for (std::uint32_t depth = 0; depth <= 255; ++depth) {
            fields f;
            f.color = static_cast<std::uint8_t>(color);
            f.depth = static_cast<std::uint8_t>(depth);
            const auto data = ihdr_of(f);
            const bool colour_known =
                color == 0 || color == 2 || color == 3 || color == 4 || color == 6;
            if (!colour_known) {
                check_ihdr_refused(data, "color_type");
                continue;
            }
            if (!pair_is_allowed(f.color, f.depth)) {
                check_ihdr_refused(data, "bit_depth");
                continue;
            }
            const auto result = png_parse_ihdr(std::span<const std::byte>(data), k_ihdr_offset);
            GLINTFX_CHECK(result.has_value());
            GLINTFX_CHECK(result.value().color_type == f.color);
            GLINTFX_CHECK(result.value().depth == f.depth);
            ++accepted;
        }
    }
    std::println("every_colour_type_and_bit_depth_pair: accepted={} of 65536", accepted);
    GLINTFX_CHECK_EQ(accepted, std::size_t{15});
}

// B-07 to B-14 and the cross-group pairs of C-07 (D-WP1-0175): the field that comes first in the
// file wins. Width before height; colour type; bit depth; compression before filter; interlace.
GLINTFX_TEST(ihdr_field_refusals_in_order) {
    // B-07: the data is not 13 bytes.
    check_ihdr_refused(png_bytes(12, std::byte{0}), "ihdr");
    check_ihdr_refused(png_bytes(14, std::byte{0}), "ihdr");

    // B-08 and B-09: a side of 0, and a side above 2147483647.
    fields width_zero;
    width_zero.width = 0;
    check_ihdr_refused(ihdr_of(width_zero), "width");
    fields width_high;
    width_high.width = 0x80000000U;
    check_ihdr_refused(ihdr_of(width_high), "width");
    fields height_zero;
    height_zero.height = 0;
    check_ihdr_refused(ihdr_of(height_zero), "height");
    fields height_high;
    height_high.height = 0x80000000U;
    check_ihdr_refused(ihdr_of(height_high), "height");

    // B-12 and B-13: compression and filter.
    fields compression;
    compression.compression = 1;
    check_ihdr_refused(ihdr_of(compression), "compression_method");
    fields filter;
    filter.filter = 1;
    check_ihdr_refused(ihdr_of(filter), "filter_method");

    // B-14: interlace other than 0 and 1.
    fields interlace;
    interlace.interlace = 2;
    check_ihdr_refused(ihdr_of(interlace), "interlace_method");

    // Cross-group pairs (C-07): the first in the file wins.
    fields width_and_colour;
    width_and_colour.width = 0;
    width_and_colour.color = 9;
    check_ihdr_refused(ihdr_of(width_and_colour), "width");

    fields colour_and_depth;
    colour_and_depth.color = 9;
    colour_and_depth.depth = 3;
    check_ihdr_refused(ihdr_of(colour_and_depth), "color_type");

    fields depth_and_compression;
    depth_and_compression.color = 0;
    depth_and_compression.depth = 3;
    depth_and_compression.compression = 1;
    check_ihdr_refused(ihdr_of(depth_and_compression), "bit_depth");

    fields filter_and_interlace;
    filter_and_interlace.filter = 1;
    filter_and_interlace.interlace = 2;
    check_ihdr_refused(ihdr_of(filter_and_interlace), "filter_method");

    // D-WP1-0175: two defects in the same group: the one in the field that comes first in the file.
    fields both_sides;
    both_sides.width = 0;
    both_sides.height = 0;
    check_ihdr_refused(ihdr_of(both_sides), "width");

    fields both_methods;
    both_methods.compression = 1;
    both_methods.filter = 1;
    check_ihdr_refused(ihdr_of(both_methods), "compression_method");

    // Accepted: interlace 1 (Adam7) reads as adam7 in read_info (the refusal of B-23 is the
    // IMG-PNG's).
    fields adam7;
    adam7.interlace = 1;
    const auto accepted = png_parse_ihdr(std::span<const std::byte>(ihdr_of(adam7)), k_ihdr_offset);
    GLINTFX_CHECK(accepted.has_value());
    GLINTFX_CHECK(accepted.value().interlace == 1);
}
