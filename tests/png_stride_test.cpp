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

// png_stride_test.cpp - IMG-PNG, rows longer than the smallest
// (gltfx_png_destination::bytes_per_row). Only the first min_bytes_per_row bytes of each row are
// written; the rest of each row, and every byte past height * bytes_per_row, are never written.
// Each record is decoded tight and with padding; the padded image must equal the tight one row by
// row, and the marked padding must not change.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;

constexpr std::size_t k_pad = 5;
constexpr std::byte k_mark{0xEE};

} // namespace

// P-22: each row's padding is never written, for every colour type and depth the kit accepts.
// P-23: the byte after the last row, the extra one, is never written either.
GLINTFX_TEST(row_padding_and_tail_never_written) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default") {
            continue;
        }
        const std::size_t tight_row = std::size_t{record->width} * 4;
        const std::size_t padded_row = tight_row + k_pad;
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
        GLINTFX_CHECK(sizes.has_value());
        std::vector<std::byte> scratch(sizes.value().min_scratch_bytes);
        std::vector<std::byte> tight(sizes.value().min_pixels_bytes);
        const image::gltfx_png_destination tight_dest{image::gltfx_png_output_format::rgba8, tight,
                                                      tight_row, scratch};
        GLINTFX_CHECK(image::gltfx_png_decode(kit_file(*record), tight_dest, kit_options(*record))
                          .has_value());
        std::vector<std::byte> padded(std::size_t{record->height} * padded_row + 9, k_mark);
        const image::gltfx_png_destination padded_dest{image::gltfx_png_output_format::rgba8,
                                                       padded, padded_row, scratch};
        GLINTFX_CHECK(image::gltfx_png_decode(kit_file(*record), padded_dest, kit_options(*record))
                          .has_value());
        for (std::size_t row = 0; row < record->height; ++row) {
            for (std::size_t i = 0; i < tight_row; ++i) {
                GLINTFX_CHECK(padded[row * padded_row + i] == tight[row * tight_row + i]);
            }
            for (std::size_t i = tight_row; i < padded_row; ++i) {
                GLINTFX_CHECK(padded[row * padded_row + i] == k_mark);
            }
        }
        for (std::size_t i = std::size_t{record->height} * padded_row; i < padded.size(); ++i) {
            GLINTFX_CHECK(padded[i] == k_mark);
        }
        ++checked;
    }
    GLINTFX_CHECK(checked > 0);
}

// P-23: the extra row past the image is never written, checked as the guard above (kept as its own
// name because the text proves it separately).
GLINTFX_TEST(extra_row_never_written) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default") {
            continue;
        }
        const std::size_t row = std::size_t{record->width} * 4 + k_pad;
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
        GLINTFX_CHECK(sizes.has_value());
        std::vector<std::byte> scratch(sizes.value().min_scratch_bytes);
        std::vector<std::byte> pixels(std::size_t{record->height} * row + row, k_mark);
        const image::gltfx_png_destination destination{image::gltfx_png_output_format::rgba8,
                                                       pixels, row, scratch};
        GLINTFX_CHECK(image::gltfx_png_decode(kit_file(*record), destination, kit_options(*record))
                          .has_value());
        for (std::size_t i = std::size_t{record->height} * row; i < pixels.size(); ++i) {
            GLINTFX_CHECK(pixels[i] == k_mark);
        }
        ++checked;
    }
    GLINTFX_CHECK(checked > 0);
}
