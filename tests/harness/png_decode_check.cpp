// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/png_decode_kit.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

#include "glintfx/image/png_decode.hpp"
#include "glintfx/image/png_info.hpp"

// png_decode_check.cpp - the test side of the decode kit (IMG-PNG). The ficha table below is copied
// from the errata (N4, section 4), not read from the library, so a wrong mapping there is seen.

namespace glintfx::test_support {

namespace image = glintfx::image;

namespace {

constexpr std::uint64_t k_fnv_offset = 0xcbf29ce484222325ULL;
constexpr std::uint64_t k_fnv_prime = 0x100000001b3ULL;
constexpr std::string_view k_internal = "internal:";

// The errata's ficha for each internal inflate rule (errata N4, section 4, the table of the rules).
constexpr std::array<std::array<std::string_view, 2>, 18> k_rule_fichas = {{
    {{"zlib_compression_method", "zlib_header"}},
    {{"zlib_window_size", "zlib_header"}},
    {{"zlib_header_check", "zlib_header"}},
    {{"zlib_preset_dictionary", "zlib_dictionary"}},
    {{"block_type_reserved", "deflate_block_type"}},
    {{"stored_length_mismatch", "deflate_stored_length"}},
    {{"literal_length_count", "deflate_code_lengths"}},
    {{"distance_count", "deflate_code_lengths"}},
    {{"repeat_without_previous", "deflate_code_lengths"}},
    {{"repeat_past_end", "deflate_code_lengths"}},
    {{"code_oversubscribed", "deflate_code_lengths"}},
    {{"code_incomplete", "deflate_code_lengths"}},
    {{"end_of_block_missing", "deflate_code_lengths"}},
    {{"length_symbol_undefined", "deflate_symbol"}},
    {{"distance_symbol_undefined", "deflate_distance"}},
    {{"distance_too_far_back", "deflate_distance"}},
    {{"adler32_mismatch", "zlib_checksum"}},
    {{"need_input", "image_data_truncated"}},
}};

// The kit's spelling of a public refusal: its code name and its rejected value.
std::string code_name(gltfx_err_code code) {
    switch (code) {
    case gltfx_err_code::parse_failure:
        return "parse_failure";
    case gltfx_err_code::unsupported:
        return "unsupported";
    case gltfx_err_code::limit_exceeded:
        return "limit_exceeded";
    case gltfx_err_code::invalid_argument:
        return "invalid_argument";
    default:
        return "other";
    }
}

std::string refusal_text(const gltfx_err &error) {
    return code_name(error.code()) + ":" + std::string(error.rejected_value());
}

// The record's refusal in the kit's spelling; "internal:<rule>" resolves to parse_failure:<ficha>.
std::string expected_refusal(const png_decode_fixture &record) {
    const std::string_view refusal = record.refusal;
    if (refusal == "ok") {
        return {};
    }
    if (refusal.substr(0, k_internal.size()) == k_internal) {
        return "parse_failure:" +
               std::string(expected_ficha_of_rule(refusal.substr(k_internal.size())));
    }
    return std::string(refusal);
}

std::string refusal_mismatch(const png_decode_fixture &record, const gltfx_err &error) {
    const std::string want = expected_refusal(record);
    const std::string got = refusal_text(error);
    if (want != got) {
        return std::string(record.name) + ": refusal " + got + " want " + want;
    }
    if (error.byte_offset() != record.offset) {
        return std::string(record.name) + ": byte_offset differs";
    }
    return {};
}

} // namespace

const png_decode_fixture *decode_kit_find(std::string_view name) noexcept {
    for (const png_decode_fixture *record : decode_kit_all()) {
        if (record->name == name) {
            return record;
        }
    }
    return nullptr;
}

std::span<const std::byte> kit_file(const png_decode_fixture &record) noexcept {
    return std::span<const std::byte>(reinterpret_cast<const std::byte *>(record.file.data()),
                                      record.file.size());
}

image::gltfx_png_read_options kit_options(const png_decode_fixture &record) noexcept {
    image::gltfx_png_read_options options{};
    options.verify_checksums = record.verify_checksums;
    if (record.options == "max_2_31_1") {
        options.max_width = 2147483647U;
        options.max_height = 2147483647U;
        options.max_pixels = std::numeric_limits<std::uint64_t>::max();
    }
    return options;
}

std::uint64_t fnv1a64(std::span<const std::byte> bytes) noexcept {
    std::uint64_t hash = k_fnv_offset;
    for (const std::byte value : bytes) {
        hash ^= std::to_integer<std::uint64_t>(value);
        hash *= k_fnv_prime;
    }
    return hash;
}

bool kit_checksum_expected(const png_decode_fixture &record) noexcept {
    // Two records have a stream that holds more data after the last row, so the decode stops there
    // and never reads the checksum: P-30 (the group), and the P-06 bomb (its block expands past the
    // image).
    constexpr std::string_view k_bomb = "bomba-expansao-bloco-fixo-1mib";
    const bool goes_on = record.group == "P-30" || record.name == k_bomb;
    return record.verify_checksums && record.zlib_verdict.substr(0, 2) == "ok" && !goes_on;
}

std::string_view expected_ficha_of_rule(std::string_view rule) noexcept {
    for (const auto &entry : k_rule_fichas) {
        if (entry[0] == rule) {
            return entry[1];
        }
    }
    return {};
}

glintfx::gltfx_rslt<image::gltfx_png_decoded>
// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
kit_decode(std::span<const std::byte> file, const image::gltfx_png_read_options &options,
           std::vector<std::byte> &pixels) noexcept {
    pixels.clear();
    const auto sizes =
        image::gltfx_png_decode_sizes(file, image::gltfx_png_output_format::rgba8, options);
    if (!sizes.has_value()) {
        return glintfx::gltfx_rslt<image::gltfx_png_decoded>::err(sizes.err());
    }
    pixels.assign(sizes.value().min_pixels_bytes, std::byte{0});
    std::vector<std::byte> scratch(sizes.value().min_scratch_bytes);
    const image::gltfx_png_destination destination{image::gltfx_png_output_format::rgba8, pixels,
                                                   sizes.value().min_bytes_per_row, scratch};
    auto decoded = image::gltfx_png_decode(file, destination, options);
    if (!decoded.has_value()) {
        pixels.clear();
    }
    return decoded;
}

namespace {

// Computes the verdict of one record; kit_check_record() reports it on stderr when it is not empty.
std::string verdict_of(const png_decode_fixture &record);

} // namespace

std::string kit_check_record(const png_decode_fixture &record) {
    std::string verdict = verdict_of(record);
    if (!verdict.empty()) {
        (void)std::fprintf(stderr, "kit: %s\n", verdict.c_str());
    }
    return verdict;
}

namespace {

std::string verdict_of(const png_decode_fixture &record) {
    const auto options = kit_options(record);
    if (record.options == "max_2_31_1") {
        // dec_342 is checked on its sizes only: its image needs more memory than any machine has.
        const auto sizes = image::gltfx_png_decode_sizes(
            kit_file(record), image::gltfx_png_output_format::rgba8, options);
        if (!sizes.has_value()) {
            return refusal_mismatch(record, sizes.err());
        }
        return expected_refusal(record).empty()
                   ? std::string{}
                   : std::string(record.name) + ": sizes accepted but the record refuses";
    }
    std::vector<std::byte> pixels;
    const auto decoded = kit_decode(kit_file(record), options, pixels);
    if (!decoded.has_value()) {
        return refusal_mismatch(record, decoded.err());
    }
    if (!expected_refusal(record).empty()) {
        return std::string(record.name) + ": decoded but the record refuses";
    }
    const glintfx::gltfx_pixel_format want_label =
        record.label == "linear" ? glintfx::gltfx_pixel_format::rgba8_linear_straight
                                 : glintfx::gltfx_pixel_format::rgba8_srgb_straight;
    if (decoded.value().pixel_format != want_label) {
        return std::string(record.name) + ": label differs";
    }
    if (fnv1a64(pixels) != record.rgba8_fnv1a64) {
        return std::string(record.name) + ": rgba8 digest differs";
    }
    return {};
}

} // namespace

} // namespace glintfx::test_support
