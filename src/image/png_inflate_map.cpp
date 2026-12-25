// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_inflate_map.hpp"

namespace glintfx::image::detail {

using compression::detail::inflate_refusal;

// One switch over every refusal of the inflate, with no default: a value the inflate adds later
// fails to compile here instead of falling into a ficha by accident. `none` (a refused inflate with
// no reason) is the image data ending early, never a success (D-WP1-0160).
png_refusal png_map_inflate_refusal(inflate_refusal reason, std::uint64_t offset) noexcept {
    switch (reason) {
    case inflate_refusal::zlib_compression_method:
    case inflate_refusal::zlib_window_size:
    case inflate_refusal::zlib_header_check:
        return png_refusal{png_refusal_code::parse_failure, "zlib_header", offset};
    case inflate_refusal::zlib_preset_dictionary:
        return png_refusal{png_refusal_code::parse_failure, "zlib_dictionary", offset};
    case inflate_refusal::block_type_reserved:
        return png_refusal{png_refusal_code::parse_failure, "deflate_block_type", offset};
    case inflate_refusal::stored_length_mismatch:
        return png_refusal{png_refusal_code::parse_failure, "deflate_stored_length", offset};
    case inflate_refusal::literal_length_count:
    case inflate_refusal::distance_count:
    case inflate_refusal::repeat_without_previous:
    case inflate_refusal::repeat_past_end:
    case inflate_refusal::code_oversubscribed:
    case inflate_refusal::code_incomplete:
    case inflate_refusal::end_of_block_missing:
        return png_refusal{png_refusal_code::parse_failure, "deflate_code_lengths", offset};
    case inflate_refusal::length_symbol_undefined:
        return png_refusal{png_refusal_code::parse_failure, "deflate_symbol", offset};
    case inflate_refusal::distance_symbol_undefined:
    case inflate_refusal::distance_too_far_back:
        return png_refusal{png_refusal_code::parse_failure, "deflate_distance", offset};
    case inflate_refusal::adler32_mismatch:
        return png_refusal{png_refusal_code::parse_failure, "zlib_checksum", offset};
    case inflate_refusal::none:
        return png_refusal{png_refusal_code::parse_failure, "image_data_truncated", offset};
    }
    return png_refusal{png_refusal_code::parse_failure, "image_data_truncated", offset};
}

} // namespace glintfx::image::detail
