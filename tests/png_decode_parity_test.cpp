// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "glintfx/image/png_decode.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_decode_parity_test.cpp - IMG-PNG, the rgba8 output against the kit: the digest of every
// record the kit accepts (every colour type, depth and filter), the tRNS key at its stored depth,
// the echo of the header and the destination, and the colour chunks, which must change no pixel.
// The digest and the label are the kit's; the colour chunks are inserted after the IHDR of a real
// record.

namespace {

namespace image = glintfx::image;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_check_record;
using glintfx::test_support::kit_decode;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_bytes;
using glintfx::test_support::png_decode_fixture;

// The first record the kit accepts with the given colour type and depth, the default options.
const png_decode_fixture *ok_record(std::uint8_t color_type, std::uint8_t depth) {
    for (const auto *record : decode_kit_all()) {
        if (record->refusal == "ok" && record->options == "default" &&
            record->color_type == color_type && record->bit_depth == depth) {
            return record;
        }
    }
    return nullptr;
}

// The bytes of a record with `chunks` inserted right after its IHDR (33 bytes: signature and IHDR).
png_bytes with_chunks_after_ihdr(std::span<const std::byte> file,
                                 const std::vector<std::pair<const char *, png_bytes>> &chunks) {
    constexpr std::size_t k_prefix = 33;
    png_bytes out(file.begin(), file.begin() + k_prefix);
    for (const auto &[type, data] : chunks) {
        png_builder_append_chunk(out, type, data);
    }
    out.reserve(out.size() + (file.size() - k_prefix));
    for (std::size_t at = k_prefix; at < file.size(); ++at) {
        out.push_back(file[at]);
    }
    return out;
}

// The digest of a file decoded to rgba8 with the default options, or 0 when it is refused.
std::uint64_t digest_of(std::span<const std::byte> file, const png_decode_fixture &record) {
    std::vector<std::byte> pixels;
    const auto decoded = kit_decode(file, kit_options(record), pixels);
    GLINTFX_CHECK(decoded.has_value());
    return glintfx::test_support::fnv1a64(pixels);
}

} // namespace

// P-07: the rgba8 digest of every record matches on this target (the kit's digest, from the
// oracle).
GLINTFX_TEST(output_digest_matches_on_every_target) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok") {
            continue;
        }
        GLINTFX_CHECK(kit_check_record(*record).empty());
        ++checked;
    }
    GLINTFX_CHECK(checked > 0);
}

// P-15: every colour type the text names decodes to rgba8, for each depth the kit covers.
GLINTFX_TEST(rgba8_of_every_colour_type_depth_and_filter) {
    for (const std::uint8_t color_type :
         {std::uint8_t{0}, std::uint8_t{2}, std::uint8_t{3}, std::uint8_t{4}, std::uint8_t{6}}) {
        const auto *record = ok_record(color_type, 8);
        if (record == nullptr) {
            // Colour type 4 carries no 8-bit record in some kits; it must still exist at some
            // depth.
            bool seen = false;
            for (const auto *candidate : decode_kit_all()) {
                if (candidate->refusal == "ok" && candidate->color_type == color_type) {
                    GLINTFX_CHECK(kit_check_record(*candidate).empty());
                    seen = true;
                }
            }
            GLINTFX_CHECK(seen);
            continue;
        }
        GLINTFX_CHECK(kit_check_record(*record).empty());
    }
}

// P-16: a tRNS key is compared at the depth the file stores it at; every record that carries one
// decodes to its digest, so the alpha it gives is the one the kit's oracle gave.
GLINTFX_TEST(trns_key_compared_at_stored_depth) {
    std::size_t with_trns = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->trns.empty()) {
            continue;
        }
        GLINTFX_CHECK(kit_check_record(*record).empty());
        ++with_trns;
    }
    GLINTFX_CHECK(with_trns > 0);
}

// P-25: the decoded values echo the header and the destination, for every accepted record.
GLINTFX_TEST(decoded_echoes_header_and_destination) {
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default") {
            continue;
        }
        std::vector<std::byte> pixels;
        const auto decoded = kit_decode(kit_file(*record), kit_options(*record), pixels);
        GLINTFX_CHECK(decoded.has_value());
        GLINTFX_CHECK(decoded.value().width == record->width);
        GLINTFX_CHECK(decoded.value().height == record->height);
        GLINTFX_CHECK(decoded.value().bytes_per_row == std::size_t{record->width} * 4);
        GLINTFX_CHECK(decoded.value().output_format == image::gltfx_png_output_format::rgba8);
    }
}

// P-03: the colour chunks (gAMA, cHRM, sRGB) change no pixel of the image they are inserted into.
GLINTFX_TEST(colour_chunks_change_no_byte) {
    const auto *record = ok_record(2, 8);
    GLINTFX_CHECK(record != nullptr);
    const std::uint64_t base = digest_of(kit_file(*record), *record);
    png_bytes gama{std::byte{0}, std::byte{0}, std::byte{0xB1}, std::byte{0x8F}};
    png_bytes chrm(32, std::byte{0x1});
    png_bytes srgb{std::byte{0}};
    const png_bytes file =
        with_chunks_after_ihdr(kit_file(*record), {{"gAMA", gama}, {"cHRM", chrm}, {"sRGB", srgb}});
    GLINTFX_CHECK(digest_of(file, *record) == base);
}

// P-84: the background and the significant bits change no pixel (bKGD and sBIT are read, not
// applied).
GLINTFX_TEST(background_and_significant_bits_change_no_pixel) {
    const auto *record = ok_record(2, 8);
    GLINTFX_CHECK(record != nullptr);
    const std::uint64_t base = digest_of(kit_file(*record), *record);
    png_bytes bkgd{std::byte{0},   std::byte{200}, std::byte{0},
                   std::byte{100}, std::byte{0},   std::byte{50}};
    png_bytes sbit{std::byte{8}, std::byte{8}, std::byte{8}};
    const png_bytes file =
        with_chunks_after_ihdr(kit_file(*record), {{"bKGD", bkgd}, {"sBIT", sbit}});
    GLINTFX_CHECK(digest_of(file, *record) == base);
}
