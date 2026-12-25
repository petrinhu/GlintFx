// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>

#include "compression/deflate_format.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// compression_format_test.cpp - IMG-MODULES (TODO.md), TDD red/green for
// the format constants of src/compression/deflate_format.hpp. Each expected
// value below is transcribed again from the norm (RFC 1951 for deflate,
// RFC 1950 for the zlib wrapper), with the section and sentence beside it.
// None of them is copied from the header under test.

// RFC 1951 section 2: "limits distances to 32K bytes and lengths to 258
// bytes"; section 3.2.5: "the distance is drawn from (1..32,768)".
GLINTFX_TEST(deflate_window_size_is_32768) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_window_size,
                     static_cast<std::size_t>(32768));
}

// RFC 1951 section 3.2.5: "the length is drawn from (3..258)".
GLINTFX_TEST(deflate_match_length_range_is_3_to_258) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_match_min,
                     static_cast<std::size_t>(3));
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_match_max,
                     static_cast<std::size_t>(258));
}

// RFC 1951 section 3.2.7: "HLIT, # of Literal/Length codes - 257 (257 - 286)"
// and "HDIST ... (1 - 32)"; section 3.2.6: "distance codes 30- 31 will never
// actually occur in the compressed data".
GLINTFX_TEST(deflate_symbol_counts_match_rfc1951) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_literal_length_symbols,
                     static_cast<std::size_t>(286));
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_length_symbol_base,
                     static_cast<std::size_t>(257));
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_distance_symbols,
                     static_cast<std::size_t>(30));
}

// RFC 1951 section 3.2.7: the code lengths are themselves sent with the
// alphabet "0 - 15: Represent code lengths of 0 - 15", so no Huffman code in a
// deflate stream is longer than 15 bits.
GLINTFX_TEST(deflate_max_code_length_is_15) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_max_code_length,
                     static_cast<std::uint8_t>(15));
}

// RFC 1951 section 3.2.7: "HCLEN, # of Code Length codes - 4 (4 - 19)".
GLINTFX_TEST(deflate_code_length_codes_count_is_19) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_code_length_symbols,
                     static_cast<std::size_t>(19));
}

// RFC 1951 section 2: "non-compressible blocks are limited to 65,535 bytes".
GLINTFX_TEST(deflate_stored_block_max_is_65535) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_stored_block_max,
                     static_cast<std::size_t>(65535));
}

// RFC 1950 section 2.2: "CM = 8 denotes the "deflate" compression method".
GLINTFX_TEST(zlib_compression_method_is_deflate_8) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_zlib_cm_deflate, static_cast<std::uint8_t>(8));
}

// RFC 1950 section 2.2: "Values of CINFO above 7 are not allowed in this
// version of the specification", and "CINFO=7 indicates a 32K window size".
GLINTFX_TEST(zlib_max_cinfo_is_7) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_zlib_max_cinfo, static_cast<std::uint8_t>(7));
}

// RFC 1950 section 2.2: "(CMF*256 + FLG), is a multiple of 31".
GLINTFX_TEST(zlib_header_check_modulus_is_31) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_zlib_header_check_modulus,
                     static_cast<std::uint16_t>(31));
}

// RFC 1950 section 2.2 (ADLER32): "Both sums are done modulo 65521".
GLINTFX_TEST(adler32_modulus_is_65521) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_adler32_modulus,
                     static_cast<std::uint32_t>(65521));
}

// IMG-INFLATE, commit 2: the length and distance tables of RFC 1951 section 3.2.5, and the order of
// the code length code lengths of section 3.2.7. Each base plus 2^extra must reach the next base,
// so a transcription slip shows as a gap or an overlap. The one overlap the norm leaves open is
// symbol 284 with extra 31, which reaches 258 (the same length as symbol 285). The leader decided
// on 04/12/26 to refuse it (D-WP1-0069): the table keeps the overlap, and the inflate refuses it by
// the symbol, not by the table.
GLINTFX_TEST(deflate_length_table_has_29_entries_from_3_to_258) {
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_length_base.size(), std::size_t{29});
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_length_base.front(),
                     static_cast<std::uint16_t>(3));
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_length_base.back(),
                     static_cast<std::uint16_t>(258));
    GLINTFX_CHECK_EQ(glintfx::compression::detail::k_deflate_length_extra.back(),
                     static_cast<std::uint8_t>(0));
}

GLINTFX_TEST(deflate_length_ranges_tile_the_symbols_except_the_open_284_overlap) {
    const auto &base = glintfx::compression::detail::k_deflate_length_base;
    const auto &extra = glintfx::compression::detail::k_deflate_length_extra;
    for (std::size_t index = 0; index + 1 < base.size(); ++index) {
        const std::uint32_t reach = base[index] + (1U << extra[index]);
        if (index == 27) {
            GLINTFX_CHECK_EQ(reach, std::uint32_t{259}); // 284: 227 + 31 = 258 = symbol 285
        } else {
            GLINTFX_CHECK_EQ(reach, static_cast<std::uint32_t>(base[index + 1]));
        }
    }
}

GLINTFX_TEST(deflate_distance_ranges_tile_the_window_up_to_32768) {
    const auto &base = glintfx::compression::detail::k_deflate_distance_base;
    const auto &extra = glintfx::compression::detail::k_deflate_distance_extra;
    GLINTFX_CHECK_EQ(base.size(), std::size_t{30});
    for (std::size_t index = 0; index + 1 < base.size(); ++index) {
        GLINTFX_CHECK_EQ(base[index] + (1U << extra[index]),
                         static_cast<std::uint32_t>(base[index + 1]));
    }
    GLINTFX_CHECK_EQ(base.back() + (1U << extra.back()), std::uint32_t{32769});
}

GLINTFX_TEST(code_length_order_starts_with_16_and_ends_with_15) {
    const auto &order = glintfx::compression::detail::k_deflate_code_length_order;
    GLINTFX_CHECK_EQ(order.size(), std::size_t{19});
    GLINTFX_CHECK_EQ(order.front(), static_cast<std::uint8_t>(16));
    GLINTFX_CHECK_EQ(order.back(), static_cast<std::uint8_t>(15));
}
