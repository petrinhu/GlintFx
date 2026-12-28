// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <string_view>

#include "glintfx/image/png_decode.hpp"
#include "glintfx/image/png_info.hpp"

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_walk_parity_test.cpp - IMG-PNG, the decode and the reading calls agree on the chunk walk.
// Every refusal the walk gives gltfx_png_read_info() is the one gltfx_png_decode_sizes() gives
// (same code, token and byte offset); the decode adds only its own refusals, the image data and the
// interlace and the limits of the pixels, and never another walk refusal for a file the read
// accepts.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;

bool decode_only_token(std::string_view token) {
    constexpr std::string_view kTokens[] = {
        "zlib_header",
        "zlib_dictionary",
        "deflate_block_type",
        "deflate_stored_length",
        "deflate_code_lengths",
        "deflate_symbol",
        "deflate_distance",
        "image_data_truncated",
        "filter_type",
        "palette_index",
        "zlib_checksum",
        "interlace_method",
        "pixels",
        "output_format",
        "bytes_per_row",
        "scratch",
    };
    for (const auto candidate : kTokens) {
        if (token == candidate) {
            return true;
        }
    }
    return false;
}

} // namespace

// P-39: the same walk refusal (code, token, byte offset) from the reading call and from the size
// call.
GLINTFX_TEST(same_refusal_from_every_reading_call) {
    std::size_t refused = 0;
    for (const auto *record : decode_kit_all()) {
        const auto info = image::gltfx_png_read_info(kit_file(*record), kit_options(*record));
        if (info.has_value()) {
            continue;
        }
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
        GLINTFX_CHECK(!sizes.has_value());
        GLINTFX_CHECK(sizes.err().code() == info.err().code());
        GLINTFX_CHECK(sizes.err().rejected_value() == info.err().rejected_value());
        GLINTFX_CHECK(sizes.err().byte_offset() == info.err().byte_offset());
        ++refused;
    }
    GLINTFX_CHECK(refused > 0);
}

// P-55: for a file the walk accepts, a decode refusal is one of the decode's own; never a walk
// refusal.
GLINTFX_TEST(decode_adds_only_its_own_refusals) {
    std::size_t accepted = 0;
    for (const auto *record : decode_kit_all()) {
        const auto info = image::gltfx_png_read_info(kit_file(*record), kit_options(*record));
        if (!info.has_value()) {
            continue;
        }
        ++accepted;
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(*record), image::gltfx_png_output_format::rgba8, kit_options(*record));
        if (!sizes.has_value()) {
            GLINTFX_CHECK(decode_only_token(sizes.err().rejected_value()));
        }
    }
    GLINTFX_CHECK(accepted > 0);
}
