// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/export.hpp>
#include <glintfx/image/png_info.hpp>

// image/png_decode.hpp - how this library decodes a PNG file that is already
// in memory into memory the caller owns, and hands the result to the
// texture.
//
// TWO CALLS, AND NO MEMORY ASKED FOR ON SUCCESS: first ask how much memory
// the image needs (gltfx_png_decode_sizes), then give that memory and decode
// into it (gltfx_png_decode). No call of this header asks for memory when it
// succeeds. An image larger than the limits is refused by the first call,
// before anyone gives it memory. On a refusal, the returned gltfx_err may
// ask for memory to carry its context (rejected_value() and byte_offset());
// without that memory it degrades to the code alone, and the call still
// returns (docs/api-conventions.md R3). No call ends the process. One
// exception, in a Debug build of the Microsoft library only (its iterator
// debugging on, the default of its Debug configuration): building that
// context can itself ask for memory inside a function that promised not to
// throw, and without that memory the process ends. It is a known defect of
// this library, the same for every refusal that carries a context
// (docs/api-conventions.md R3; scope decisions 13 and 15).
// Proved by: png_decode_no_alloc_test (the global allocator is replaced and
// counts zero calls through every successful call of this header).
//
//     // `file` is the whole PNG file, as bytes.
//     const auto sizes = gltfx_png_decode_sizes(file, gltfx_png_output_format::rgba8);
//     if (sizes.has_error()) { /* see the refusals of each call below */ }
//     std::vector<std::byte> pixels(sizes.value().min_pixels_bytes);
//     std::vector<std::byte> scratch(sizes.value().min_scratch_bytes);
//     const gltfx_png_destination destination{
//         .output_format = gltfx_png_output_format::rgba8,
//         .pixels = pixels,
//         .bytes_per_row = sizes.value().min_bytes_per_row,
//         .scratch = scratch,
//     };
//     const auto decoded = gltfx_png_decode(file, destination);
//     if (decoded.has_value()) {
//         const auto view = gltfx_png_texture_view(decoded.value(), pixels);
//         // view.value() is the gltfx_image_view that create_texture() reads.
//     }
//
// THE COLOUR IS NEVER CHANGED: no gamma, no colour profile and no colour
// conversion is ever applied. Each pixel is only expanded to the output form
// (gltfx_png_output_format), and the label of gltfx_png_decoded says what
// the file declares about the bytes. What the file declares about colour,
// and which declaration decides, is read by image/png_color.hpp.
//
// ANY BYTES: whatever `file` holds, every call of this header ends in a
// success or in a refusal. It never reads outside `file`, never writes a
// byte the destination does not give it (gltfx_png_destination), and never
// ends the process (except as TWO CALLS says, in a Debug build of the
// Microsoft library). "Whatever `file` holds" is tested on many files, never
// on every one: the fixtures below, cut and changed byte by byte.
// A fuzzer, on the project's server, also feeds these calls files a machine
// makes.
// Proved by: png_hostile_sweep_test (every fixture cut at every byte, and
// each of its bytes replaced by fixed values, through every call of this
// header, under the address and undefined-behaviour sanitizers too).
//
// THE WORK of a call is at most proportional to the bytes of `file` plus the
// bytes the call writes, whatever the file holds: a long run of empty IDAT
// chunks costs its bytes and nothing more, and compressed data that would
// expand past the image is never decompressed.
// Proved by: png_decode_work_test (a work counter the library keeps for its
// tests, on hostile files).
//
// THE SAME EVERYWHERE: the same file, options and destination give the same
// bytes and the same result, or the same refusal, on every platform this
// library supports.
// Proved by: png_decode_parity_test (each fixture's output digest is written
// in the test, and the test runs on every target of the project's CI).
//
// THE ONE-CALL FORMS: image/png_decode_owned.hpp asks for the memory on your
// side of the library and decodes into it; platform/asset/png_file.hpp also
// reads the file from disk first.

// THREADS: the calls of this library that read a PNG (this header,
// image/png_info.hpp, image/png_color.hpp and image/png_text.hpp) keep no
// state between calls and share none. That is proved by construction, never
// by a test: no global or static variable that changes, a CRC table built at
// compile time, and all the state of a call on its stack or in the memory
// its caller gives it. So several may run at the same time on different
// threads, on the same `file` too, as long as no two of them are given
// memory to write that overlaps (pixels or scratch).

// Several threads that read and decode the same file at once each get the
// answer one thread alone gets.
// Proved by: png_decode_concurrent_test (one file read and decoded at once
// by several threads, each answer against the expected one).

namespace glintfx::image {

// The form in which gltfx_png_decode() writes each pixel.
//
// APPEND-ONLY (GODS_LAWS.md GL-26): a value is never renumbered nor reused,
// and later versions add values after the last one. Do not write a `switch`
// over this enum without a default: a value this build does not know is
// refused by name, never read as undefined behaviour
// (docs/api-conventions.md R4).
enum class gltfx_png_output_format : std::uint8_t {
    // Not a form. It is the value of a destination that does not say its
    // form, and it is refused by name (invalid_argument, rejected_value()
    // "output_format").
    unspecified = 0,
    // Four bytes per pixel, from any PNG: red, green, blue and alpha, in
    // that order, 8 bits each, alpha straight (not multiplied into the
    // colour). Each PNG becomes rgba8 so:
    //   - greyscale: red, green and blue all take the grey sample;
    //   - truecolour: red, green and blue as stored;
    //   - indexed: the PLTE entry the index names;
    //   - alpha: the stored alpha sample; for an image without an alpha
    //     channel, 255, except where the tRNS chunk says otherwise: in an
    //     indexed image, the alpha it gives each palette entry (255 for the
    //     entries it does not reach); in a greyscale or truecolour image,
    //     0 on every pixel whose stored samples equal the ones tRNS names
    //     (masked to the bit depth), compared before any rescaling. The
    //     colour of such a pixel is kept;
    //   - a 16-bit sample becomes 8 bits by the rounding formula of PNG 3,
    //     section 13.12: floor(sample * 255 / 65535 + 0.5);
    //   - a 1-, 2- or 4-bit sample is scaled to 0..255 exactly (times 255,
    //     85 or 17);
    //   - bKGD and sBIT change no pixel: the image is never drawn over the
    //     background (image/png_info.hpp), and every sample is rescaled
    //     from its full bit depth, never from the bits sBIT names
    //     (image/png_color.hpp).
    // Proved by: png_decode_parity_test (every colour type, bit depth and
    // filter, pixel by pixel against the pixels the fixture generator chose).
    // Proved by: png_depth_scale_test (every value of a 16-bit sample, and of
    // the 1-, 2- and 4-bit samples, against the formula).
    rgba8 = 1,
};

// The memory one decode needs, for one image in one output form. Each
// number is the SMALLEST that gltfx_png_decode() accepts; more is accepted.
struct gltfx_png_sizes {
    // Size of the image in pixels, as its IHDR chunk declares it.
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // Bytes of one row of output: width times the bytes of one pixel of
    // the output form (gltfx_png_output_format says how many). A destination
    // may use longer rows.
    std::size_t min_bytes_per_row = 0;
    // Bytes the pixels need at that row length: height * min_bytes_per_row.
    // With longer rows, they need height * bytes_per_row.
    std::size_t min_pixels_bytes = 0;
    // Bytes of working memory the decode needs (gltfx_png_destination).
    // Take it from here every time: what it holds, and so how many bytes it
    // takes, is the library's own business and can change between versions.
    std::size_t min_scratch_bytes = 0;
};

// Walks `file` (the whole PNG file) as image/png_info.hpp says (THE CHUNK
// WALK) and answers how much memory gltfx_png_decode() needs to write the
// image in `output_format`. Reads `file` only during this call and keeps
// nothing. The refusals, the first that applies wins (an argument refusal
// attaches no byte_offset(), which then reads 0, docs/api-conventions.md R4):
//   - every refusal of the chunk walk, with `options`;
//   - invalid_argument, rejected_value() "output_format": `output_format`
//     is unspecified, or a value this build does not know;
//   - unsupported, rejected_value() "interlace_method", byte_offset() at
//     IHDR: the image is interlaced (Adam7). This version decodes only
//     images that are not.
//   - limit_exceeded, rejected_value() "pixels": a byte count of the image
//     in this form does not fit in std::size_t.
// Proved by: png_decode_sizes_test (each refusal a file can reach, by name
// and in this order; the sizes of every colour type and bit depth) and
// png_byte_count_seam_test (the byte count that does not fit in std::size_t,
// on the count both calls share).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_sizes>
gltfx_png_decode_sizes(std::span<const std::byte> file, gltfx_png_output_format output_format,
                       const gltfx_png_read_options &options = {}) noexcept;

// Where gltfx_png_decode() writes, and in which form. The library writes
// into this memory only during the call and keeps no pointer to it.
struct gltfx_png_destination {
    // No default on purpose: the field must be written. `unspecified` is
    // refused by name.
    gltfx_png_output_format output_format = gltfx_png_output_format::unspecified;
    // The image, row after row from the top, each row from the left: row r
    // starts at byte r * bytes_per_row. At least height * bytes_per_row
    // bytes, sharing no byte with `file`.
    std::span<std::byte> pixels{};
    // Bytes from the start of one row to the start of the next, at least
    // min_bytes_per_row (gltfx_png_sizes). Of each row, only the first
    // min_bytes_per_row bytes are written; the rest of each row, and every
    // byte past height * bytes_per_row, are never written.
    std::size_t bytes_per_row = 0;
    // Working memory, at least min_scratch_bytes (gltfx_png_sizes), with any
    // alignment, sharing no byte with `file` nor with `pixels`. What it holds
    // before and after the call means nothing, so the same memory may serve
    // one decode after another.
    std::span<std::byte> scratch{};
};

// What a successful gltfx_png_decode() wrote.
struct gltfx_png_decoded {
    // Size of the image in pixels.
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // As given in the destination.
    std::size_t bytes_per_row = 0;
    gltfx_png_output_format output_format = gltfx_png_output_format::unspecified;
    // For an rgba8 image, what the deciding colour declaration says of its
    // colour bytes (core/image_view.hpp): rgba8_linear_straight when the
    // colour chunk that decides declares linear light (image/png_color.hpp,
    // linear_declared), and rgba8_srgb_straight in every other case, a file
    // that declares nothing included. The label is read from the file; the
    // pixels are never converted to make it true.
    // Proved by: png_decode_label_test (each interpretation of
    // image/png_color.hpp, and the label it gives).
    gltfx_pixel_format pixel_format = gltfx_pixel_format::unspecified;
    // true: the checksum of the image data (Adler-32) was read and matched.
    // false: it was not checked, for one of two reasons: verify_checksums
    // was false, or the compressed data went on after the last row (the
    // decode stops at the last row, never decompresses the rest, and so
    // never reaches the checksum). Refuse the image yourself on false if
    // you need the check.
    bool zlib_checksum_checked = false;
};

// Decodes `file` (the whole PNG file) into `destination`, in the form
// destination.output_format. Reads `file` only during this call and keeps
// nothing. A success writes every row, from the top.
//
// THE IMAGE DATA is the content of the IDAT chunks, one after the other: a
// single zlib stream (RFC 1950) around deflate data (RFC 1951). Bytes after
// the end of that stream, in its last IDAT chunk or in IDAT chunks after it,
// are ignored (PNG 3, section 11.2.3); their checksums are still checked.
// When the stream holds more data after the last row, the decode stops at
// the last row, never decompresses the rest, and says so in
// zlib_checksum_checked.
//
// THE REFUSALS, the first that applies wins (an argument refusal attaches
// no byte_offset(), which then reads 0):
//   - every refusal of the chunk walk (image/png_info.hpp), with `options`;
//   - invalid_argument, rejected_value() "output_format": as in
//     gltfx_png_decode_sizes();
//   - unsupported, rejected_value() "interlace_method": as in
//     gltfx_png_decode_sizes();
//   - limit_exceeded, rejected_value() "pixels": as in
//     gltfx_png_decode_sizes();
//   - invalid_argument, rejected_value() "bytes_per_row": shorter than
//     min_bytes_per_row;
//   - invalid_argument, rejected_value() "pixels": shorter than
//     height * bytes_per_row, counted so that the product never wraps (a
//     bytes_per_row large enough to wrap it is refused too), or sharing a
//     byte with `file`;
//   - invalid_argument, rejected_value() "scratch": shorter than
//     min_scratch_bytes, or sharing a byte with `file` or with `pixels`;
//   - parse_failure, for the image data, with byte_offset() at the start of
//     the first IDAT chunk:
//       "zlib_header": the first two bytes break RFC 1950, section 2.2;
//       "zlib_dictionary": they ask for a preset dictionary, which PNG 3,
//         section 10.1, forbids;
//       "deflate_block_type": a block of the reserved type 3;
//       "deflate_stored_length": a stored block whose length and its
//         one's complement disagree;
//       "deflate_code_lengths": more than 286 literal/length or 30 distance
//         codes, a repeat with no code length before it or past the last one,
//         or a Huffman code that is over-full, incomplete outside the one case
//         RFC 1951 allows, or with no end-of-block code;
//       "deflate_symbol": a length code 286 or 287, or 284 with extra bits 31;
//       "deflate_distance": a distance code RFC 1951 does not define (30
//         and 31), or a distance that reaches back before the first byte;
//       "image_data_truncated": the data ends before the last row;
//       "filter_type": a row whose filter type is above 4 (PNG 3,
//         section 9.2);
//       "palette_index": an index of an indexed image at or past the end
//         of the palette (PNG 3, section 11.2.2);
//       "zlib_checksum": the stream ends with the last row and its
//         checksum does not match, while verify_checksums is true.
// After a refusal, no part of the destination is the image: rows may be
// partly written, and `scratch` means nothing. The bytes the call never
// writes (gltfx_png_destination) stay as they were, whatever happens.
// Proved by: png_byte_count_seam_test (the byte count that does not fit in
// std::size_t, on the count both calls share).
// Proved by: png_decode_arguments_test (each argument refusal by name and in
// this order, a height of 2 with a bytes_per_row of 2^63 and an empty
// `pixels` among them, and the bytes never written left as they were).
// Proved by: png_image_data_test (each image-data refusal, the ignored
// trailing bytes and the stream that goes on, each fixture with the verdict
// of an independent zlib decoder next to it).
// Proved by: png_stride_test (rows longer than the smallest, for every
// colour type and bit depth: the bytes past each row stay as they were).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_decoded>
gltfx_png_decode(std::span<const std::byte> file, const gltfx_png_destination &destination,
                 const gltfx_png_read_options &options = {}) noexcept;

// The bridge to the texture: a gltfx_image_view (core/image_view.hpp) of
// the pixels gltfx_png_decode() wrote, the form create_texture() of the 2D
// renderer reads. `pixels` is the destination's pixels; the view covers its
// first height * bytes_per_row bytes and carries the label of `decoded`.
// Nothing is copied: the view points into `pixels`, which must outlive it.
// The refusals, the first that applies wins:
//   - invalid_argument, rejected_value() "width" or "height": a side of
//     `decoded` is zero, refused by name in that order, as create_texture()
//     refuses it;
//   - invalid_argument, rejected_value() "output_format": `decoded` is not
//     rgba8, the only form a texture reads;
//   - invalid_argument, rejected_value() "pixel_format": the label of
//     `decoded` is unspecified, or a value this build does not know;
//   - invalid_argument, rejected_value() "bytes_per_row": shorter than
//     width * 4, the row of rgba8;
//   - invalid_argument, rejected_value() "pixels": `pixels` is shorter than
//     height * bytes_per_row, counted so that the product never wraps.
// Proved by: png_texture_view_test (the view of a decode is the one the
// texture accepts; each refusal by name and in this order, for every two
// refusals that one input can carry at once, a zero side, and a height of 2
// with a bytes_per_row of 2^63 and an empty `pixels` among them).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_image_view>
gltfx_png_texture_view(const gltfx_png_decoded &decoded,
                       std::span<const std::byte> pixels) noexcept;

} // namespace glintfx::image
