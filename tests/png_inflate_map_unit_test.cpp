// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <string_view>

#include "compression/inflate_state.hpp"
#include "image/png_inflate_map.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// png_inflate_map_unit_test.cpp - IMG-PNG, the internal refusals of the inflate turned into the
// public fichas of image/png_decode.hpp (errata N4, section 4; ordem section 2.3). Each row of the
// table is written here by hand, and a refusal outside it has no ficha and fails the build (the
// switch has no default).

namespace {

using glintfx::compression::detail::inflate_refusal;
using glintfx::image::detail::png_map_inflate_refusal;

struct row {
    inflate_refusal reason{};
    std::string_view ficha{};
};

constexpr row k_table[] = {
    {inflate_refusal::zlib_compression_method, "zlib_header"},
    {inflate_refusal::zlib_window_size, "zlib_header"},
    {inflate_refusal::zlib_header_check, "zlib_header"},
    {inflate_refusal::zlib_preset_dictionary, "zlib_dictionary"},
    {inflate_refusal::block_type_reserved, "deflate_block_type"},
    {inflate_refusal::stored_length_mismatch, "deflate_stored_length"},
    {inflate_refusal::literal_length_count, "deflate_code_lengths"},
    {inflate_refusal::distance_count, "deflate_code_lengths"},
    {inflate_refusal::repeat_without_previous, "deflate_code_lengths"},
    {inflate_refusal::repeat_past_end, "deflate_code_lengths"},
    {inflate_refusal::code_oversubscribed, "deflate_code_lengths"},
    {inflate_refusal::code_incomplete, "deflate_code_lengths"},
    {inflate_refusal::end_of_block_missing, "deflate_code_lengths"},
    {inflate_refusal::length_symbol_undefined, "deflate_symbol"},
    {inflate_refusal::distance_symbol_undefined, "deflate_distance"},
    {inflate_refusal::distance_too_far_back, "deflate_distance"},
    {inflate_refusal::adler32_mismatch, "zlib_checksum"},
    {inflate_refusal::none, "image_data_truncated"},
};

} // namespace

// Every refusal of the inflate maps to its ficha, as parse_failure, at the offset given.
GLINTFX_TEST(every_inflate_refusal_maps_to_its_ficha) {
    for (const row &entry : k_table) {
        const auto mapped = png_map_inflate_refusal(entry.reason, 41);
        GLINTFX_CHECK(mapped.code == glintfx::image::detail::png_refusal_code::parse_failure);
        GLINTFX_CHECK(mapped.token == entry.ficha);
        GLINTFX_CHECK(mapped.offset == 41);
    }
}
