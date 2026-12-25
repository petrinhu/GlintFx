// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "glintfx/image/png_decode.hpp"

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_texture_view_test.cpp - IMG-PNG, gltfx_png_texture_view(): the bridge to the texture. Its
// refusals by name and in the order of the text (width, height, output_format, pixel_format,
// bytes_per_row, pixels), and the view of a real decode. The expected refusals come from the text,
// not the function.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_decode;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;

// A decoded image by hand: the bridge reads only these fields.
image::gltfx_png_decoded made(std::uint32_t width, std::uint32_t height, std::size_t bytes_per_row,
                              image::gltfx_png_output_format form,
                              glintfx::gltfx_pixel_format label) {
    image::gltfx_png_decoded decoded{};
    decoded.width = width;
    decoded.height = height;
    decoded.bytes_per_row = bytes_per_row;
    decoded.output_format = form;
    decoded.pixel_format = label;
    return decoded;
}

void check_refused(const glintfx::gltfx_rslt<glintfx::gltfx_image_view> &view, const char *token) {
    GLINTFX_CHECK(!view.has_value());
    GLINTFX_CHECK(view.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(view.err().rejected_value() == token);
}

} // namespace

// P-37: the view of a real decode is the one the texture accepts: its size and label echo the
// decode.
GLINTFX_TEST(view_of_a_decode_passes_the_texture_check) {
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default") {
            continue;
        }
        std::vector<std::byte> pixels;
        const auto decoded = kit_decode(kit_file(*record), kit_options(*record), pixels);
        GLINTFX_CHECK(decoded.has_value());
        const auto view = image::gltfx_png_texture_view(decoded.value(), pixels);
        GLINTFX_CHECK(view.has_value());
        GLINTFX_CHECK(view.value().width == record->width);
        GLINTFX_CHECK(view.value().height == record->height);
        GLINTFX_CHECK(view.value().bytes_per_row == decoded.value().bytes_per_row);
        GLINTFX_CHECK(view.value().pixel_format == decoded.value().pixel_format);
        GLINTFX_CHECK(view.value().pixels.size() ==
                      std::size_t{record->height} * record->width * 4);
        return;
    }
    GLINTFX_CHECK(false);
}

// P-37: a height of 2 with a bytes_per_row of 2^63 and no pixels: the product wraps, pixels is
// named.
GLINTFX_TEST(height_2_bytes_per_row_2_pow_63_empty_pixels_refused) {
    const auto decoded = made(1, 2, std::size_t{1} << 63, image::gltfx_png_output_format::rgba8,
                              glintfx::gltfx_pixel_format::rgba8_srgb_straight);
    check_refused(image::gltfx_png_texture_view(decoded, std::span<const std::byte>{}), "pixels");
}

// P-37: a zero side is refused by name before any other check, width first.
GLINTFX_TEST(zero_side_refused_by_name_before_pixels) {
    const auto zero_width = made(0, 3, 4, image::gltfx_png_output_format::unspecified,
                                 glintfx::gltfx_pixel_format::unspecified);
    check_refused(image::gltfx_png_texture_view(zero_width, std::span<const std::byte>{}), "width");
    const auto zero_height = made(3, 0, 12, image::gltfx_png_output_format::rgba8,
                                  glintfx::gltfx_pixel_format::rgba8_srgb_straight);
    check_refused(image::gltfx_png_texture_view(zero_height, std::span<const std::byte>{}),
                  "height");
}

// P-37: the bridge refusals in the text's order, each alone then with the one after it.
GLINTFX_TEST(bridge_refusals_in_order) {
    std::vector<std::byte> small(16);
    // output_format before pixel_format: an unspecified form with an unspecified label names the
    // form.
    const auto form = made(2, 2, 8, image::gltfx_png_output_format::unspecified,
                           glintfx::gltfx_pixel_format::unspecified);
    check_refused(image::gltfx_png_texture_view(form, small), "output_format");
    // pixel_format before bytes_per_row: an unknown label with a short row names the label.
    const auto label = made(2, 2, 1, image::gltfx_png_output_format::rgba8,
                            glintfx::gltfx_pixel_format::unspecified);
    check_refused(image::gltfx_png_texture_view(label, small), "pixel_format");
    // bytes_per_row before pixels: a row shorter than width * 4 names the row, with no pixels at
    // all.
    const auto row = made(2, 2, 7, image::gltfx_png_output_format::rgba8,
                          glintfx::gltfx_pixel_format::rgba8_srgb_straight);
    check_refused(image::gltfx_png_texture_view(row, std::span<const std::byte>{}),
                  "bytes_per_row");
    // pixels: a row that is long enough, and pixels one byte short of height * bytes_per_row.
    const auto short_pixels = made(2, 2, 8, image::gltfx_png_output_format::rgba8,
                                   glintfx::gltfx_pixel_format::rgba8_srgb_straight);
    check_refused(
        image::gltfx_png_texture_view(short_pixels, std::span<const std::byte>(small).first(15)),
        "pixels");
}
