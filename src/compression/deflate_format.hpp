// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// deflate_format.hpp - IMG-MODULES (TODO.md): the format constants that this
// file gathers, all transcribed from norms and checked by
// tests/compression_format_test.cpp. The file reunites three norm sections:
// the deflate stream (RFC 1951), its zlib wrapper (RFC 1950), and the Adler-32
// modulus, which RFC 1950 section 2.2 defines (the zlib checksum is Adler-32
// and is the envelope's trailer). Internal to the library: this header is not
// installed and has no code. The CRC-32 and Adler-32 routines and the inflate
// decoder come in later slices (IMG-INFLATE, IMG-PNG-CHUNKS).

namespace glintfx::compression::detail {

// RFC 1951 section 2: deflate limits distances to 32K bytes; section 3.2.5:
// the distance is drawn from (1..32,768).
inline constexpr std::size_t k_deflate_window_size = 32768;

// RFC 1951 section 3.2.5: the match length is drawn from (3..258).
inline constexpr std::size_t k_deflate_match_min = 3;
inline constexpr std::size_t k_deflate_match_max = 258;

// RFC 1951 section 3.2.7: HLIT, # of Literal/Length codes - 257 (257 - 286).
// The 286 symbols are the 257 literal/length base symbols plus the 29
// length codes (section 3.2.5), which the static_assert below ties together.
inline constexpr std::size_t k_deflate_literal_length_symbols = 286;
inline constexpr std::size_t k_deflate_length_symbol_base = 257;
inline constexpr std::size_t k_deflate_length_code_count = 29;

// RFC 1951 section 3.2.7: the code lengths are sent with the alphabet "0 - 15:
// Represent code lengths of 0 - 15", so no Huffman code in a deflate stream is
// longer than 15 bits. The norm states the cap through this alphabet; it does
// not spell the number out in a sentence.
inline constexpr std::uint8_t k_deflate_max_code_length = 15;

// RFC 1951 section 3.2.6: distance codes 30 and 31 "will never actually occur
// in the compressed data", so 30 distance symbols are valid.
inline constexpr std::size_t k_deflate_distance_symbols = 30;

// RFC 1951 section 3.2.7: HCLEN, # of Code Length codes - 4 (4 - 19).
inline constexpr std::size_t k_deflate_code_length_symbols = 19;

// RFC 1951 section 2: non-compressible (stored) blocks are limited to 65,535
// bytes.
inline constexpr std::size_t k_deflate_stored_block_max = 65535;

// RFC 1950 section 2.2: "CM = 8 denotes the "deflate" compression method".
inline constexpr std::uint8_t k_zlib_cm_deflate = 8;

// RFC 1950 section 2.2: CINFO is the base-2 logarithm of the window size minus
// eight; "Values of CINFO above 7 are not allowed in this version".
inline constexpr std::uint8_t k_zlib_max_cinfo = 7;

// RFC 1950 section 2.2: "(CMF*256 + FLG), is a multiple of 31".
inline constexpr std::uint16_t k_zlib_header_check_modulus = 31;

// RFC 1950 section 2.2 (ADLER32): "Both sums are done modulo 65521".
inline constexpr std::uint32_t k_adler32_modulus = 65521;

// RFC 1950 section 2.2: the window is 2^(CINFO + 8), so the largest window is
// the deflate window of RFC 1951.
static_assert(k_deflate_window_size ==
              (std::size_t{1} << (static_cast<std::size_t>(k_zlib_max_cinfo) + 8U)));

// RFC 1951 section 3.2.7: 286 = 257 + 29.
static_assert(k_deflate_literal_length_symbols ==
              k_deflate_length_symbol_base + k_deflate_length_code_count);

// RFC 1951 section 3.2.5: base length and extra bits for the length symbols 257 to 285 (index 0 to
// 28). Symbol 285 has no extra bits and length 258. Checked for tiling by
// compression_format_test.cpp.
inline constexpr std::array<std::uint16_t, 29> k_deflate_length_base = {
    3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
    31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
inline constexpr std::array<std::uint8_t, 29> k_deflate_length_extra = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

// RFC 1951 section 3.2.5: base distance and extra bits for the distance symbols 0 to 29 (index 0 to
// 29).
inline constexpr std::array<std::uint16_t, 30> k_deflate_distance_base = {
    1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
inline constexpr std::array<std::uint8_t, 30> k_deflate_distance_extra = {
    0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
    6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

// RFC 1951 section 3.2.7: the order in which the code length code lengths are sent.
inline constexpr std::array<std::uint8_t, 19> k_deflate_code_length_order = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

} // namespace glintfx::compression::detail
