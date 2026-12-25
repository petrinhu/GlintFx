// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "glintfx/image/png_decode.hpp"

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_decode_sizes_test.cpp - IMG-PNG, gltfx_png_decode_sizes(). The sizes of every record of the
// kit and each refusal by name, in the order of the text (image/png_decode.hpp,
// gltfx_png_decode_sizes). Every expected value is the record's (its width, height and refusal) or
// the text's rule, never a value read back from the function.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::decode_kit_find;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;

const glintfx::test_support::png_decode_fixture &record_named(std::string_view name) {
    const auto *record = decode_kit_find(name);
    GLINTFX_CHECK(record != nullptr);
    return *record;
}

} // namespace

// P-14: the form is unspecified (0) or a value this build does not know, refused by name.
GLINTFX_TEST(unknown_output_format_values_refused_by_name) {
    const auto &record = record_named("ihdr-maior-limites-maximos");
    for (const std::uint8_t value : {std::uint8_t{0}, std::uint8_t{7}, std::uint8_t{255}}) {
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(record), static_cast<image::gltfx_png_output_format>(value),
            kit_options(record));
        GLINTFX_CHECK(!sizes.has_value());
        GLINTFX_CHECK(sizes.err().code() == glintfx::gltfx_err_code::invalid_argument);
        GLINTFX_CHECK(sizes.err().rejected_value() == "output_format");
        GLINTFX_CHECK(sizes.err().byte_offset() == 0);
    }
}

// P-19: every record the kit accepts gives the sizes its IHDR states, for every colour type and
// depth.
GLINTFX_TEST(sizes_of_every_colour_type_and_depth) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default") {
            continue;
        }
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
        GLINTFX_CHECK(sizes.has_value());
        GLINTFX_CHECK(sizes.value().width == record->width);
        GLINTFX_CHECK(sizes.value().height == record->height);
        GLINTFX_CHECK(sizes.value().min_bytes_per_row == std::size_t{record->width} * 4);
        GLINTFX_CHECK(sizes.value().min_pixels_bytes ==
                      std::size_t{record->height} * sizes.value().min_bytes_per_row);
        GLINTFX_CHECK(sizes.value().min_scratch_bytes > 0);
        ++checked;
    }
    GLINTFX_CHECK(checked > 0);
}

// P-20: the walk's refusals come first; then the form; then the interlace. A walk refusal wins over
// an unspecified form, and an unspecified form wins over an interlaced image.
GLINTFX_TEST(sizes_refusals_in_order) {
    // A file the walk refuses, asked for the unspecified form: the walk's refusal wins.
    for (const auto *record : decode_kit_all()) {
        if (record->refusal.substr(0, 13) != "parse_failure") {
            continue;
        }
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::unspecified, kit_options(*record));
        GLINTFX_CHECK(!sizes.has_value());
        GLINTFX_CHECK(sizes.err().code() == glintfx::gltfx_err_code::parse_failure);
        break;
    }
    // An interlaced image asked for the unspecified form: the form is refused first.
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "unsupported:interlace_method") {
            continue;
        }
        const auto form = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::unspecified, kit_options(*record));
        GLINTFX_CHECK(form.err().rejected_value() == "output_format");
        return;
    }
    GLINTFX_CHECK(false);
}

// P-21: an interlaced image is refused by name, byte_offset at the IHDR (byte 8).
GLINTFX_TEST(interlaced_refused_by_name) {
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "unsupported:interlace_method") {
            continue;
        }
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
        GLINTFX_CHECK(!sizes.has_value());
        GLINTFX_CHECK(sizes.err().code() == glintfx::gltfx_err_code::unsupported);
        GLINTFX_CHECK(sizes.err().rejected_value() == "interlace_method");
        GLINTFX_CHECK(sizes.err().byte_offset() == 8);
        return;
    }
    GLINTFX_CHECK(false);
}

// P-71: the largest side the text allows, 2^31-1 by 2^31-1, is sized without a refusal.
GLINTFX_TEST(largest_rgba8_ihdr_sizes_without_refusal) {
    const auto &record = record_named("ihdr-maior-limites-maximos");
    const auto sizes = image::gltfx_png_decode_sizes(
        kit_file(record), image::gltfx_png_output_format::rgba8, kit_options(record));
    GLINTFX_CHECK(sizes.has_value());
    GLINTFX_CHECK(sizes.value().width == 2147483647U);
    GLINTFX_CHECK(sizes.value().min_bytes_per_row == std::size_t{2147483647U} * 4);
}
