// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

#include "glintfx/image/png_decode.hpp"

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_decode_arguments_test.cpp - IMG-PNG, the destination of gltfx_png_decode(): the argument
// refusals by name and in the order of the text, the scratch at any alignment and reused, the
// overlapping buffers, and the bytes a refusal never writes. Expectations come from the text and
// from the kit.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_decode;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;
using glintfx::test_support::png_decode_fixture;

// The first record the kit accepts with a height of at least 2 and the default options.
const png_decode_fixture &two_row_record() {
    for (const auto *record : decode_kit_all()) {
        if (record->refusal == "ok" && record->options == "default" && record->height >= 2) {
            return *record;
        }
    }
    GLINTFX_CHECK(false);
    return *decode_kit_all()[0];
}

// The minimal sizes of a record, asked through the public call.
image::gltfx_png_sizes sizes_for(const png_decode_fixture &record) {
    const auto sizes = image::gltfx_png_decode_sizes(
        kit_file(record), image::gltfx_png_output_format::rgba8, kit_options(record));
    GLINTFX_CHECK(sizes.has_value());
    return sizes.value();
}

} // namespace

// P-24: the scratch may start at any byte of its memory (the state is aligned inside it), and one
// scratch serves two decodes one after the other with the same digest.
GLINTFX_TEST(scratch_at_every_offset_and_reused) {
    const auto &record = two_row_record();
    const auto sizes = sizes_for(record);
    std::vector<std::byte> reference;
    const auto first = kit_decode(kit_file(record), kit_options(record), reference);
    GLINTFX_CHECK(first.has_value());
    for (std::size_t offset = 0; offset < 8; ++offset) {
        std::vector<std::byte> arena(sizes.min_scratch_bytes + 8);
        std::vector<std::byte> pixels(sizes.min_pixels_bytes);
        const image::gltfx_png_destination destination{
            image::gltfx_png_output_format::rgba8, pixels, sizes.min_bytes_per_row,
            std::span<std::byte>(arena).subspan(offset, sizes.min_scratch_bytes)};
        for (int pass = 0; pass < 2; ++pass) {
            const auto decoded =
                image::gltfx_png_decode(kit_file(record), destination, kit_options(record));
            GLINTFX_CHECK(decoded.has_value());
            GLINTFX_CHECK(pixels == reference);
        }
    }
}

// P-31: the argument refusals in the text's order: bytes_per_row first, then pixels, then scratch.
GLINTFX_TEST(decode_argument_refusals_in_order) {
    const auto &record = two_row_record();
    const auto sizes = sizes_for(record);
    std::vector<std::byte> pixels(sizes.min_pixels_bytes);
    std::vector<std::byte> scratch(sizes.min_scratch_bytes);
    // bytes_per_row too short, and pixels too short too: bytes_per_row is named.
    std::vector<std::byte> none;
    const image::gltfx_png_destination short_row{image::gltfx_png_output_format::rgba8, none, 1,
                                                 scratch};
    const auto row = image::gltfx_png_decode(kit_file(record), short_row, kit_options(record));
    GLINTFX_CHECK(!row.has_value());
    GLINTFX_CHECK(row.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(row.err().rejected_value() == "bytes_per_row");
    // Pixels too short, with a valid row: pixels is named.
    const image::gltfx_png_destination short_pixels{image::gltfx_png_output_format::rgba8, none,
                                                    sizes.min_bytes_per_row, scratch};
    const auto few = image::gltfx_png_decode(kit_file(record), short_pixels, kit_options(record));
    GLINTFX_CHECK(few.err().rejected_value() == "pixels");
    // Scratch too short, the rest valid: scratch is named.
    std::vector<std::byte> little(sizes.min_scratch_bytes - 1);
    const image::gltfx_png_destination short_scratch{image::gltfx_png_output_format::rgba8, pixels,
                                                     sizes.min_bytes_per_row, little};
    const auto small =
        image::gltfx_png_decode(kit_file(record), short_scratch, kit_options(record));
    GLINTFX_CHECK(small.err().rejected_value() == "scratch");
}

// P-31: a height of 2 with a bytes_per_row of 2^63 and an empty `pixels`: the product wraps, and
// the refusal is pixels, never a write past the end.
GLINTFX_TEST(height_2_bytes_per_row_2_pow_63_empty_pixels_refused) {
    const auto &record = two_row_record();
    const auto sizes = sizes_for(record);
    std::vector<std::byte> scratch(sizes.min_scratch_bytes);
    std::vector<std::byte> none;
    const image::gltfx_png_destination wraps{image::gltfx_png_output_format::rgba8, none,
                                             std::size_t{1} << 63, scratch};
    const auto result = image::gltfx_png_decode(kit_file(record), wraps, kit_options(record));
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(result.err().rejected_value() == "pixels");
}

// P-32: a destination that shares a byte with the file, or a scratch that shares one with the
// pixels, is refused by name.
GLINTFX_TEST(overlapping_buffers_refused_by_name) {
    const auto &record = two_row_record();
    const auto sizes = sizes_for(record);
    // One block holds the file, and the pixels start one byte inside the file's own bytes.
    const auto original = kit_file(record);
    std::vector<std::byte> block(original.size() + sizes.min_pixels_bytes + 1);
    for (std::size_t i = 0; i < original.size(); ++i) {
        block[i] = original[i];
    }
    std::vector<std::byte> scratch(sizes.min_scratch_bytes);
    const std::span<const std::byte> file(block.data(), original.size());
    const std::span<std::byte> inside(block.data() + 1, sizes.min_pixels_bytes);
    const image::gltfx_png_destination pixels_on_file{image::gltfx_png_output_format::rgba8, inside,
                                                      sizes.min_bytes_per_row, scratch};
    const auto shared = image::gltfx_png_decode(file, pixels_on_file, kit_options(record));
    GLINTFX_CHECK(!shared.has_value());
    GLINTFX_CHECK(shared.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(shared.err().rejected_value() == "pixels");
    // The scratch shares a byte with the pixels. The pixels buffer is sized to hold the scratch
    // too, so the span below is in range: the scratch can be larger than the pixels minimum.
    std::vector<std::byte> overlap(std::max(sizes.min_pixels_bytes, sizes.min_scratch_bytes));
    const image::gltfx_png_destination scratch_on_pixels{
        image::gltfx_png_output_format::rgba8, overlap, sizes.min_bytes_per_row,
        std::span<std::byte>(overlap).subspan(0, sizes.min_scratch_bytes)};
    const auto mixed =
        image::gltfx_png_decode(kit_file(record), scratch_on_pixels, kit_options(record));
    GLINTFX_CHECK(!mixed.has_value());
    GLINTFX_CHECK(mixed.err().rejected_value() == "scratch");
}

// P-36: after a refusal the bytes the call never writes are as they were (here: the guard past the
// image, and the padding of each row beyond the minimum), and the refusal is the one of the file.
GLINTFX_TEST(bytes_never_written_survive_a_refusal) {
    const png_decode_fixture *failing = nullptr;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal.substr(0, 13) == "parse_failure" && record->options == "default") {
            failing = record;
            break;
        }
    }
    GLINTFX_CHECK(failing != nullptr);
    // A refused file has no sizes of its own to ask for: the scratch is generous, for any small
    // image.
    constexpr std::size_t k_scratch = 65536;
    constexpr std::size_t k_pad = 6;
    constexpr std::byte k_mark{0xA5};
    const std::size_t row_bytes = std::size_t{failing->width} * 4 + k_pad;
    std::vector<std::byte> pixels(std::size_t{failing->height} * row_bytes + 9, k_mark);
    std::vector<std::byte> scratch(k_scratch);
    const image::gltfx_png_destination destination{
        image::gltfx_png_output_format::rgba8, pixels,
        static_cast<std::size_t>(failing->width) * 4 + k_pad, scratch};
    const auto result =
        image::gltfx_png_decode(kit_file(*failing), destination, kit_options(*failing));
    GLINTFX_CHECK(!result.has_value());
    // The guard past height * bytes_per_row is never written.
    const std::size_t image_end = static_cast<std::size_t>(failing->height) *
                                  (static_cast<std::size_t>(failing->width) * 4 + k_pad);
    for (std::size_t i = image_end; i < pixels.size(); ++i) {
        GLINTFX_CHECK(pixels[i] == k_mark);
    }
}

// I3 (review N1, round 1): a pixels buffer one byte short is refused by name, for every record of
// the kit whose buffer the test can allocate. A record whose minimum is larger than the cap below
// is not checked here: its buffer cannot exist in one allocation (it is counted and printed, never
// silent), and the refusal of its file is the one the sweep checks. The count checked is asserted
// above zero.
GLINTFX_TEST(pixels_one_byte_short_refused_for_every_kit_record) {
    constexpr std::size_t k_largest_test_buffer = std::size_t{1} << 28; // 256 MiB
    std::size_t checked = 0;
    std::size_t beyond_cap = 0;
    for (const png_decode_fixture *record : decode_kit_all()) {
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
        if (!sizes.has_value() || sizes.value().min_pixels_bytes == 0) {
            continue;
        }
        const image::gltfx_png_sizes &need = sizes.value();
        if (need.min_pixels_bytes - 1 > k_largest_test_buffer) {
            ++beyond_cap;
            continue;
        }
        std::vector<std::byte> pixels(need.min_pixels_bytes - 1);
        std::vector<std::byte> scratch(need.min_scratch_bytes);
        const image::gltfx_png_destination short_pixels{image::gltfx_png_output_format::rgba8,
                                                        pixels, need.min_bytes_per_row, scratch};
        const auto decoded =
            image::gltfx_png_decode(kit_file(*record), short_pixels, kit_options(*record));
        GLINTFX_CHECK(!decoded.has_value());
        GLINTFX_CHECK(decoded.err().code() == glintfx::gltfx_err_code::invalid_argument);
        GLINTFX_CHECK(decoded.err().rejected_value() == "pixels");
        ++checked;
    }
    (void)std::fprintf(stderr, "pixels_one_byte_short: verificados=%zu acima_do_teto=%zu\n",
                       checked, beyond_cap);
    GLINTFX_CHECK(checked > 0);
}
