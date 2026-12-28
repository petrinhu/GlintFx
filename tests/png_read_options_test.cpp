// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string_view>

#include "glintfx/image/png_color.hpp"
#include "glintfx/image/png_info.hpp"
#include "glintfx/image/png_text.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/test_registry.hpp"

// png_read_options_test.cpp - IMG-PNG-CHUNKS, the public limits (image/png_info.hpp,
// gltfx_png_read_options). Expected values are written here from the contract (2^24 for each side,
// 2^28 for the pixels) and from the refusal order of the header (width, then height, then pixels).
// The file is built from the test's own bytes.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_builder_ihdr_data;
using glintfx::test_support::png_builder_signature;
using glintfx::test_support::png_bytes;

// A file of one IHDR of the given size (colour type 2, depth 8) and a one-byte IDAT and an IEND.
png_bytes sized_file(std::uint32_t width, std::uint32_t height) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(width, height, 8, 2));
    png_builder_append_chunk(file, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(file, "IEND", {});
    return file;
}

// Checks that a reader refused with limit_exceeded, the rejected value and the offset of the IHDR
// (byte 8).
template <typename Result> void check_limit_refusal(const Result &result, std::string_view token) {
    GLINTFX_CHECK(result.has_error());
    if (!result.has_error()) {
        return;
    }
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::limit_exceeded);
    GLINTFX_CHECK(result.err().rejected_value() == token);
    GLINTFX_CHECK_EQ(result.err().byte_offset(), std::uint64_t{8});
}

} // namespace

// P-09: the default ceilings are 2^24 for each side and 2^28 for the pixels, and the struct carries
// them.
GLINTFX_TEST(default_limits_are_2_pow_24_and_2_pow_28) {
    GLINTFX_CHECK_EQ(image::gltfx_png_default_max_side, 16777216U);
    GLINTFX_CHECK_EQ(image::gltfx_png_default_max_pixels, std::uint64_t{268435456});
    const image::gltfx_png_read_options defaults{};
    GLINTFX_CHECK_EQ(defaults.max_width, 16777216U);
    GLINTFX_CHECK_EQ(defaults.max_height, 16777216U);
    GLINTFX_CHECK_EQ(defaults.max_pixels, std::uint64_t{268435456});
    GLINTFX_CHECK(defaults.verify_checksums);
}

// P-10: each ceiling at its value passes, one below refuses; width 0 refuses; the largest values
// admit.
GLINTFX_TEST(each_limit_at_its_value_passes_and_one_past_refuses) {
    const auto file = sized_file(5, 4);

    image::gltfx_png_read_options at{};
    at.max_width = 5;
    at.max_height = 4;
    at.max_pixels = 20;
    GLINTFX_CHECK(image::gltfx_png_read_info(file, at).has_value());

    image::gltfx_png_read_options width_short = at;
    width_short.max_width = 4;
    check_limit_refusal(image::gltfx_png_read_info(file, width_short), "width");

    image::gltfx_png_read_options height_short = at;
    height_short.max_height = 3;
    check_limit_refusal(image::gltfx_png_read_info(file, height_short), "height");

    image::gltfx_png_read_options pixels_short = at;
    pixels_short.max_pixels = 19;
    check_limit_refusal(image::gltfx_png_read_info(file, pixels_short), "pixels");

    image::gltfx_png_read_options no_width{};
    no_width.max_width = 0;
    check_limit_refusal(image::gltfx_png_read_info(file, no_width), "width");

    image::gltfx_png_read_options largest{};
    largest.max_width = std::numeric_limits<std::uint32_t>::max();
    largest.max_height = std::numeric_limits<std::uint32_t>::max();
    largest.max_pixels = std::numeric_limits<std::uint64_t>::max();
    GLINTFX_CHECK(image::gltfx_png_read_info(file, largest).has_value());
}

// P-11: a limit refusal comes before any later chunk: an IHDR above the ceiling and a broken IDAT
// after it give "width", not "chunk_crc".
GLINTFX_TEST(limit_refusal_comes_before_any_later_chunk) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(9000, 1, 8, 2));
    png_builder_append_chunk(file, "IDAT", std::array<std::byte, 1>{std::byte{0}}, 0x00000001U);
    png_builder_append_chunk(file, "IEND", {});

    image::gltfx_png_read_options small{};
    small.max_width = 100;
    check_limit_refusal(image::gltfx_png_read_info(file, small), "width");
}

// The pixel product is 64 bits wide: 65536 by 65536 is 2^32, past the default ceiling of 2^28. A
// product that wrapped at 32 bits would be 0 here and pass.
GLINTFX_TEST(pixel_product_does_not_wrap_at_32_bits) {
    check_limit_refusal(image::gltfx_png_read_info(sized_file(65536, 65536)), "pixels");

    // The largest dimensions allowed (2^31 - 1 each) with the default pixel ceiling: the product is
    // about 2^62, so "pixels" refuses. A 32-bit product would be 1 and pass.
    image::gltfx_png_read_options sides_lifted{};
    sides_lifted.max_width = std::numeric_limits<std::uint32_t>::max();
    sides_lifted.max_height = std::numeric_limits<std::uint32_t>::max();
    check_limit_refusal(
        image::gltfx_png_read_info(sized_file(2147483647U, 2147483647U), sides_lifted), "pixels");

    // With every ceiling lifted the same largest size is admitted.
    image::gltfx_png_read_options everything{};
    everything.max_width = std::numeric_limits<std::uint32_t>::max();
    everything.max_height = std::numeric_limits<std::uint32_t>::max();
    everything.max_pixels = std::numeric_limits<std::uint64_t>::max();
    GLINTFX_CHECK(
        image::gltfx_png_read_info(sized_file(2147483647U, 2147483647U), everything).has_value());
}

// CVE-2014-9495 (Apendice A, P-72, the IMG-PNG-ADAM7 row that cites it): 2147483647 by 1 is refused
// as "width" at the default ceiling, before any line arithmetic.
GLINTFX_TEST(ihdr_2147483647_by_1_refused_as_width) {
    check_limit_refusal(image::gltfx_png_read_info(sized_file(2147483647U, 1U)), "width");
}

// The three readers share the walk, so one refused file gives the same code, token and offset from
// each.
GLINTFX_TEST(readers_agree_on_a_refusal) {
    const auto file = sized_file(5, 4);
    image::gltfx_png_read_options width_short{};
    width_short.max_width = 4;
    check_limit_refusal(image::gltfx_png_read_info(file, width_short), "width");
    check_limit_refusal(image::gltfx_png_read_color(file, width_short), "width");
    const auto text =
        image::gltfx_png_read_text(file, std::span<image::gltfx_png_text>{}, width_short);
    check_limit_refusal(text, "width");
}
