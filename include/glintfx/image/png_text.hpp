// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>
#include <glintfx/image/png_info.hpp>

// image/png_text.hpp - the text a PNG file carries (tEXt, zTXt and iTXt,
// PNG 3, section 11.3.3), handed over as the file stores it. Nothing is
// decompressed and nothing is converted: compressed text stays compressed,
// and Latin-1 stays Latin-1. Every view points into `file` and is valid only
// while the bytes of `file` are.
//
// A text chunk is kept when it keeps the rules of PNG 3, section 11.3.3: a
// keyword of 1 to 79 bytes, each a printable Latin-1 character or a space,
// with no space at either end and no two spaces in a row, then a zero byte;
// for zTXt, compression method 0, then the compressed text;
// for iTXt, a compression flag 0 or 1, compression method 0, and a language
// tag and a translated keyword, each ended by a zero byte. Otherwise it is
// dropped and counted (image/png_info.hpp, ANCILLARY CHUNKS). Text chunks may
// come anywhere between IHDR and IEND, as many as the file holds.
// Proved by: png_text_test (each kind of text chunk read back as stored;
// each rule broken once, dropped and counted; the two-call count).

namespace glintfx::image {

// How the bytes of gltfx_png_text::text are to be read.
enum class gltfx_png_text_encoding : std::uint8_t {
    // tEXt: Latin-1 (ISO 8859-1), not compressed.
    latin1 = 1,
    // zTXt: Latin-1, compressed (zlib, RFC 1950).
    latin1_compressed = 2,
    // iTXt with compression flag 0: UTF-8, not compressed.
    utf8 = 3,
    // iTXt with compression flag 1: UTF-8, compressed (zlib, RFC 1950).
    utf8_compressed = 4,
};

// One text chunk, as stored.
struct gltfx_png_text {
    gltfx_png_text_encoding encoding = gltfx_png_text_encoding::latin1;
    // Latin-1 bytes, without the zero byte that ends them.
    std::string_view keyword{};
    // iTXt only, empty otherwise: the language tag and the translated
    // keyword (UTF-8), as stored, without their zero bytes.
    std::string_view language_tag{};
    std::string_view translated_keyword{};
    // The text as stored, compressed or not as `encoding` says. Whoever
    // decompresses it caps the size of the result.
    std::span<const std::byte> text{};
    // Where the chunk starts in `file` (the first byte of its length field).
    std::uint64_t chunk_offset = 0;
};

// Walks `file` (the whole PNG file) as THE CHUNK WALK of image/png_info.hpp
// says, and writes its text chunks, in file order, into the first entries of
// `out`. Answers how many text chunks were kept, even when `out` holds fewer:
// call it once with an empty `out` to count, give an `out` that long, and
// call it again. Reads `file` only during this call. Refused exactly as the
// walk refuses. Memory, work and hostile bytes: as image/png_info.hpp says
// (WHATEVER THE BYTES).
[[nodiscard]] GLINTFX_API gltfx_rslt<std::size_t>
gltfx_png_read_text(std::span<const std::byte> file, std::span<gltfx_png_text> out,
                    const gltfx_png_read_options &options = {}) noexcept;

} // namespace glintfx::image
