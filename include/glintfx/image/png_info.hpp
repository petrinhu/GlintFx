// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/export.hpp>

// image/png_info.hpp - what a PNG file says about its image, read without
// decoding a pixel: size, bit depth, colour type, interlacing, animation,
// background colour, the physical size of a pixel, and how many chunks the
// library dropped or did not read; and the options every call of this
// library that reads a PNG takes (gltfx_png_read_options).
//
// THE CHUNK WALK. Every call of this library that reads a PNG first walks
// the whole file the same way, chunk after chunk, from the signature to the
// IEND chunk, with the options it was given (gltfx_png_read_options), and
// stops at the first refusal. The walk reads no image data (the compressed
// rows of the IDAT chunks).
// The same file with the same options gets the same refusal from each of
// those calls (gltfx_png_read_info, gltfx_png_read_color,
// gltfx_png_read_text, gltfx_png_decode_sizes and gltfx_png_decode): the
// same code, the same rejected_value() and the same byte_offset().
// Proved by: png_walk_parity_test (each hostile fixture through every call
// that reads a PNG: the same refusal from each).
//
// THE REFUSALS OF THE WALK, in the order the walk meets them. byte_offset()
// is the start of the chunk at fault (the first byte of its length field)
// unless said otherwise.
//   - parse_failure, "signature": `file` is shorter than 8 bytes, or does
//     not start with the PNG signature (PNG 3, section 5.2). byte_offset()
//     is 0, which reads the same as no byte_offset() attached
//     (docs/api-conventions.md R4); the code and "signature" together say
//     which refusal it is.
//   Then, for each chunk in file order:
//   - parse_failure, "chunk_length": its length is above 2147483647 (PNG 3,
//     section 5.3), or the chunk (12 bytes plus its length) does not fit in
//     what is left of `file`;
//   - parse_failure, "chunk_type": a byte of its type is not an ASCII letter
//     (PNG 3, section 5.3);
//   - parse_failure, "chunk_crc": it is critical and its checksum is wrong,
//     while verify_checksums is true;
//   - unsupported, "critical_chunk": it is critical (the first letter of its
//     type is upper case) and it is not IHDR, PLTE, IDAT nor IEND, so the
//     image holds information this library cannot interpret (PNG 3, section
//     13.1). The CgBI chunk some Apple tools write is such a chunk;
//   - parse_failure, "chunk_order": a chunk out of its place (PNG 3, section
//     5.6): the first chunk is not IHDR, even an ancillary one with a wrong
//     checksum; a second IHDR or PLTE; a PLTE after an IDAT; an IDAT after a
//     run of IDAT chunks that another chunk ended;
//   - for IHDR (PNG 3, section 11.2.1), in this order: parse_failure "ihdr"
//     (its data is not 13 bytes), "width" then "height" (0, or above
//     2147483647), "color_type" (not 0, 2, 3, 4 nor 6), "bit_depth" (a depth
//     that colour type does not allow), "compression_method" then
//     "filter_method" (not 0), "interlace_method" (neither 0 nor 1); then
//     limit_exceeded "width", then "height", then "pixels" (above max_width,
//     max_height or max_pixels of gltfx_png_read_options);
//   - parse_failure, "plte" (PNG 3, section 11.2.2): its data is empty or
//     not a multiple of 3 bytes; it holds more than 256 entries, or, in an
//     indexed image, more than its bit depth can index; it appears in a
//     greyscale image; or an indexed image reaches its first IDAT with no
//     PLTE before it (byte_offset() is then that IDAT);
//   - parse_failure, "iend": the IEND chunk carries data;
//   - parse_failure, "image_data_missing": IEND comes before any IDAT
//     (byte_offset() is IEND).
//   And when `file` ends:
//   - parse_failure, "iend_missing": `file` ends after the signature or a
//     whole chunk and IEND was never met; byte_offset() is the size of `file`.
// Nothing after IEND is read.
// Proved by: png_chunk_walk_test (each refusal of the walk, by code,
// rejected_value() and byte_offset(); the signature wrong at each byte).
// Proved by: png_ihdr_test (every pair of colour type and bit depth byte
// values: exactly the combinations PNG 3 allows pass, and each other pair is
// refused by the right name).
//
// ANCILLARY CHUNKS (the first letter of the type is lower case) never refuse
// the file (PNG 3, section 13.1), unless one comes before IHDR ("chunk_order",
// above). Each one is kept, dropped or not read, and each one that is dropped
// or not read counts once, in one counter of gltfx_png_info:
//   - dropped because its checksum is wrong, while verify_checksums is true:
//     ancillary_dropped_bad_crc;
//   - not read, because this version does not read its type, known to
//     PNG 3 or not: ancillary_not_read. This version reads tRNS, bKGD, pHYs,
//     the colour chunks of image/png_color.hpp (cICP, iCCP, sRGB, gAMA,
//     cHRM, sBIT, mDCV and cLLI), the text chunks of image/png_text.hpp
//     (tEXt, zTXt and iTXt), acTL, and the fcTL chunk that comes before the
//     first IDAT after an acTL that was kept. It reads no frame: an fcTL
//     after the first IDAT, and an fdAT, that keep their rules below are
//     counted here too;
//   - dropped because it breaks a rule below, one of image/png_color.hpp for
//     the colour chunks, or one of image/png_text.hpp for the text chunks:
//     out of its place, a repeat of a chunk that may appear once, or a
//     length or content PNG 3 does not allow: ancillary_dropped_malformed.
// A dropped chunk is read as if it were not in the file.
//   - tRNS (PNG 3, section 11.3.1.1): once, before the first IDAT and,
//     when the file has a PLTE, after it; never in an image with an alpha
//     channel; in an indexed image, 1 byte per palette entry, no more than
//     the palette holds; in a greyscale image, 2 bytes, in a truecolour one,
//     6. The bits of a sample above the bit depth are set to 0 before use.
//   - bKGD (PNG 3, section 11.3.4.1): once, before the first IDAT and, when
//     the file has a PLTE, after it; in an indexed image, 1 byte, an index
//     below the number of PLTE entries; in a greyscale image, with or
//     without alpha, 2 bytes; in a truecolour one, with or without alpha, 6.
//     The bits of a sample above the bit depth are set to 0, as for tRNS.
//   - pHYs (PNG 3, section 11.3.4.3): once, before the first IDAT, 9 bytes,
//     with the unit 0 or 1; the pixels per unit are kept as stored, 0
//     included.
//   - acTL (PNG 3, section 11.3.6.1): once, before the first IDAT, 8 bytes,
//     declaring at least one frame.
//   - fcTL before the first IDAT (PNG 3, section 11.3.6.2): once, 26 bytes,
//     sequence number 0, the width and height of IHDR, offsets 0, a dispose
//     operation from 0 to 2 and a blend operation 0 or 1.
//   - fcTL after the first IDAT (PNG 3, section 11.3.6.2): only after an
//     acTL that was kept; 26 bytes; a dispose operation from 0 to 2 and a
//     blend operation 0 or 1; the frame inside the image IHDR declares: its
//     x offset plus its width at most the width of IHDR, and its y offset
//     plus its height at most the height of IHDR, summed without wrapping.
//   - fdAT (PNG 3, section 11.3.6.3): only after the first IDAT and after
//     an acTL that was kept; at least 4 bytes, its sequence number.
// This version does not check the sequence numbers of fcTL and fdAT, nor
// the frames against the number acTL declares.
// Proved by: png_ancillary_test (each rule broken once: dropped and counted
// in the right counter; the tRNS before PLTE and the tRNS longer than the
// palette among them; each checksum damaged once).
//
// WHATEVER THE BYTES: gltfx_png_read_info(), gltfx_png_read_color()
// (image/png_color.hpp) and gltfx_png_read_text() (image/png_text.hpp) end
// in a success or in a refusal whatever `file` holds. They never read
// outside `file` and never end the process, and their work is at most
// proportional to the bytes of `file`. On success they ask for no memory; on
// a refusal, the returned gltfx_err may ask for memory to carry its context
// (rejected_value() and byte_offset()), and without that memory it degrades
// to the code alone (docs/api-conventions.md R3). One exception, in a Debug
// build of the Microsoft library only (its iterator debugging on, the
// default of its Debug configuration): building that context can itself ask
// for memory inside a function that promised not to throw, and without that
// memory the process ends. It is a known defect of this library, the same
// for every refusal that carries a context (docs/api-conventions.md R3;
// scope decisions 13 and 15). The same file and options give the same
// answer on every platform this library supports.
// "Whatever `file` holds" is tested on many files, never on every one: the
// fixtures below, cut and changed byte by byte.
// A fuzzer, on the project's server, also feeds them files a machine makes.
// Proved by: png_hostile_sweep_test (every fixture cut at every byte, and
// each of its bytes replaced by fixed values, under the address and
// undefined-behaviour sanitizers too).
// Proved by: png_read_no_alloc_test (the global allocator is replaced and
// counts zero calls through every successful read).
// Proved by: png_chunk_walk_test (a work counter on a long run of empty
// chunks; the expected answers are written in the test, which runs on every
// target of the project's CI).

namespace glintfx::image {

// THE DEFAULT LIMITS. A PNG may declare up to 2147483647 pixels per side
// (PNG 3, section 11.2.1). Unless told otherwise, every call of this library
// that reads a PNG refuses an image wider or taller than
// gltfx_png_default_max_side (2^24), or with more pixels in total than
// gltfx_png_default_max_pixels (2^28: 16384 x 16384, which is 1 GiB of
// 8-bit RGBA). The limits guard the memory of whoever decodes: this library
// asks for none, but whoever decodes does, and a file of a few bytes can
// declare an enormous image.
inline constexpr std::uint32_t gltfx_png_default_max_side = 16777216U;
inline constexpr std::uint64_t gltfx_png_default_max_pixels = 268435456U;

// How every call of this library that reads a PNG reads it. No value of
// these fields is refused: max_width 0, for instance, refuses every image.
// The limits are checked as soon as the IHDR chunk is read, before the rest
// of the file.
// Proved by: png_read_options_test (the defaults, and each limit at its
// value and one past it).
struct gltfx_png_read_options {
    // Widest image accepted, in pixels. A wider one is refused as
    // limit_exceeded, rejected_value() "width". A value above 2147483647
    // works as 2147483647, the widest a PNG can be.
    std::uint32_t max_width = gltfx_png_default_max_side;
    // Tallest image accepted, the same way: rejected_value() "height".
    std::uint32_t max_height = gltfx_png_default_max_side;
    // Most pixels in total, width x height, counted in 64 bits so that it
    // never wraps: rejected_value() "pixels".
    std::uint64_t max_pixels = gltfx_png_default_max_pixels;
    // true: the checksum of every chunk (CRC-32, PNG 3 section 5.3) is
    // checked. A wrong one in a critical chunk (IHDR, PLTE, IDAT, IEND)
    // refuses the file as parse_failure, rejected_value() "chunk_crc"; in an
    // ancillary chunk, that chunk is dropped and counted (ANCILLARY CHUNKS,
    // above).
    // The decode checks the checksum of the image data too (Adler-32,
    // RFC 1950): a wrong one refuses it ("zlib_checksum").
    // false: no checksum is checked, which is faster, and a damaged chunk is
    // read as it is.
    bool verify_checksums = true;
};

// The colour type of IHDR. Each value is the byte the file stores (PNG 3,
// section 11.2.1).
enum class gltfx_png_color_type : std::uint8_t {
    // Greyscale: one grey sample per pixel.
    gray = 0,
    // Truecolour: red, green and blue samples.
    rgb = 2,
    // Indexed-colour: one index per pixel into the palette (PLTE).
    indexed = 3,
    // Greyscale with alpha.
    gray_alpha = 4,
    // Truecolour with alpha.
    rgba = 6,
};

// The interlace method of IHDR. Each value is the byte the file stores.
enum class gltfx_png_interlace : std::uint8_t {
    // Rows stored from the top, one after the other.
    none = 0,
    // Adam7: the rows stored in seven passes (PNG 3, section 8.1).
    adam7 = 1,
};

// bKGD as stored (PNG 3, section 11.3.4.1), at the bit depth of the image,
// never rescaled; the bits above the bit depth are set to 0. Only the
// fields of the colour type are written; the others stay 0. This library
// never draws the image over it: no pixel it writes depends on it.
struct gltfx_png_background {
    // Colour types 0 and 4.
    std::uint16_t gray = 0;
    // Colour types 2 and 6.
    std::uint16_t red = 0;
    std::uint16_t green = 0;
    std::uint16_t blue = 0;
    // Colour type 3: the palette entry.
    std::uint8_t palette_index = 0;
};

// The unit of pHYs (PNG 3, section 11.3.4.3). Each value is the byte the
// file stores.
enum class gltfx_png_physical_unit : std::uint8_t {
    // Only the aspect ratio is known.
    unknown = 0,
    metre = 1,
};

// pHYs as stored: how many pixels fit in one unit, along x and along y.
struct gltfx_png_physical_dimensions {
    std::uint32_t pixels_per_unit_x = 0;
    std::uint32_t pixels_per_unit_y = 0;
    gltfx_png_physical_unit unit = gltfx_png_physical_unit::unknown;
};

// LAYOUT IS THE CONTRACT (GODS_LAWS.md GL-19): later versions add fields
// only at the end of this struct, and adding one changes its size, an ABI
// change. Before 1.0 (SOVERSION 0, GODS_LAWS.md GL-26) that is allowed and
// is announced by the version.
struct gltfx_png_info {
    // Size of the image in pixels: 1 to 2147483647 each.
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // Bits per sample as stored: 1, 2, 4, 8 or 16. In an indexed image,
    // the bits of each index; the palette itself has 8 bits per channel.
    std::uint8_t bit_depth = 0;
    gltfx_png_color_type color_type = gltfx_png_color_type::gray;
    gltfx_png_interlace interlace = gltfx_png_interlace::none;
    // ANIMATION (APNG, PNG 3, section 4.9). This version decodes only the
    // static image, the one in the IDAT chunks, and reads no frame.
    // true: an acTL chunk was kept before the first IDAT, so the file is an
    // animated PNG.
    bool is_animated = false;
    // true: an fcTL chunk was kept before the first IDAT, so the static image
    // is also the first frame of the animation (PNG 3, section 4.9.1).
    // false: the static image is not part of the animation, or the file is
    // not animated.
    bool static_image_is_first_frame = false;
    // The number of frames the acTL chunk declares; 0 when the file is not
    // animated. This version does not check the frames against it.
    std::uint32_t animation_frame_count = 0;
    // bKGD and pHYs, each when kept (ANCILLARY CHUNKS, above). has_...
    // false: the chunk was absent or dropped, and the field after it stays
    // zero. No pixel this library writes depends on either.
    bool has_background = false;
    gltfx_png_background background{};
    bool has_physical_dimensions = false;
    gltfx_png_physical_dimensions physical_dimensions{};
    // THE COUNTERS (ANCILLARY CHUNKS, above). Whoever needs every chunk
    // intact refuses the file when one of them is not 0.
    std::uint64_t ancillary_dropped_bad_crc = 0;
    std::uint64_t ancillary_dropped_malformed = 0;
    std::uint64_t ancillary_not_read = 0;
};

// Walks `file` (the whole PNG file), as THE CHUNK WALK above says, and
// answers what it says about the image. Reads `file` only during this call
// and keeps nothing. Refused exactly as the walk refuses.
// A success does not promise that the decode succeeds: the image data is
// read only by gltfx_png_decode(). With the same options, the decode can
// only add refusals of its output form, of its destination and of the image
// data.
// This version also refuses an interlaced image there (image/png_decode.hpp).
// Proved by: png_info_test (each field read back from fixtures whose values
// the generator chose, bKGD in each colour type and pHYs in both units among
// them; the layout of the struct pinned field by field).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_info>
gltfx_png_read_info(std::span<const std::byte> file,
                    const gltfx_png_read_options &options = {}) noexcept;

} // namespace glintfx::image
