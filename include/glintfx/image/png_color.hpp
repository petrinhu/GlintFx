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

// image/png_color.hpp - what a PNG file declares about its colour, and which
// declaration decides. This library never converts colour: this header says
// what the file declares, so that you can convert the pixels yourself, or
// refuse the file.
//
// THE COLOUR CHUNKS this version reads are cICP, iCCP, sRGB, gAMA and cHRM
// (PNG 3, section 11.3.2). When more than one is kept, the one with the
// lowest priority number decides (PNG 3, section 4.3): cICP (1), iCCP (2),
// sRGB (3), then cHRM and gAMA together (4). The others stay readable here
// and decide nothing. It also reads sBIT, mDCV and cLLI (PNG 3, sections
// 11.3.2.4, 11.3.2.7 and 11.3.2.8), which decide nothing: they never change
// deciding_chunk, interpretation nor the label of the pixels, and no pixel
// this library writes depends on them. Each one is kept only when it comes
// before PLTE and before the first IDAT, appears once, and keeps its rule
// below; otherwise it is dropped and counted (image/png_info.hpp, ANCILLARY
// CHUNKS).
//   - cICP (section 11.3.2.6): 4 bytes; matrix coefficients 0, since RGB is
//     the only colour model of PNG; video full range flag 0 or 1, the only
//     values it defines (another one is unexpected, section 13.2).
//   - iCCP (section 11.3.2.3): a profile name of 1 to 79 bytes, each a
//     printable Latin-1 character or a space, with no space at either end
//     and no two spaces in a row; then a zero byte; then compression method
//     0; then the compressed profile, to the end of the chunk.
//   - sRGB (section 11.3.2.5): 1 byte, a rendering intent from 0 to 3.
//   - gAMA (section 11.3.2.2): 4 bytes.
//   - cHRM (section 11.3.2.1): 32 bytes.
//   - sBIT (section 11.3.2.4): 1 byte in a greyscale image, 2 in a greyscale
//     one with alpha, 3 in a truecolour or an indexed one, 4 in a truecolour
//     one with alpha; each from 1 to the sample depth, which is 8 in an
//     indexed image.
//   - mDCV (section 11.3.2.7): 24 bytes. It is also dropped when no cICP
//     was kept by the first IDAT, since PNG 3 says a cICP chunk must
//     accompany it; a cICP dropped by its own rule takes the mDCV with it.
//   - cLLI (section 11.3.2.8): 8 bytes; a value 0, which PNG 3 reads as
//     unknown, is kept as stored.
// Nothing is decompressed: the colour profile of iCCP is handed over as the
// file stores it.
// Proved by: png_color_test (every colour chunk alone, and every pair of
// them: which one decides and what it means; sBIT, mDCV and cLLI read back
// with the values the generator chose; each rule above broken once, dropped
// and counted).

namespace glintfx::image {

// Which colour chunk decides (PNG 3, section 4.3).
enum class gltfx_png_color_chunk : std::uint8_t {
    // No colour chunk was kept.
    none = 0,
    // cICP decides (priority 1).
    cicp = 1,
    // iCCP decides (priority 2).
    iccp = 2,
    // sRGB decides (priority 3).
    srgb = 3,
    // cHRM, gAMA, or the two together, decide (they share priority 4).
    chrm_and_gama = 4,
};

// What the deciding chunk declares, read by this library. It is a reading
// of the file, never a conversion of the pixels.
enum class gltfx_png_color_interpretation : std::uint8_t {
    // No colour chunk was kept. PNG 3 names no default (section 6.1 calls
    // such samples device-dependent); this library reads them as sRGB.
    srgb_assumed = 0,
    // sRGB decides; or cICP decides with colour primaries 1, transfer
    // function 13, matrix coefficients 0 and video full range flag 1, the
    // sRGB code points of ITU-T H.273.
    srgb_declared = 1,
    // The light is linear: cICP decides with transfer function 8 (linear,
    // ITU-T H.273); or cHRM and gAMA decide and gAMA is kept with the value
    // 100000 (a gamma of 1.0).
    linear_declared = 2,
    // Any other declaration: iCCP decides (this library does not open the
    // profile); cICP decides with other code points; cHRM decides without
    // gAMA; gAMA decides with another value.
    other_declared = 3,
};

// The rendering intent of the sRGB chunk (PNG 3, section 11.3.2.5).
enum class gltfx_png_rendering_intent : std::uint8_t {
    perceptual = 0,
    relative_colorimetric = 1,
    saturation = 2,
    absolute_colorimetric = 3,
};

// The four bytes of cICP, as stored: code points of ITU-T H.273.
struct gltfx_png_cicp {
    std::uint8_t color_primaries = 0;
    std::uint8_t transfer_function = 0;
    std::uint8_t matrix_coefficients = 0;
    std::uint8_t video_full_range_flag = 0;
};

// The iCCP chunk, as stored. Both views point into `file` and are valid
// only while the bytes of `file` are.
struct gltfx_png_iccp {
    // The profile name: Latin-1 bytes as stored, without the zero byte that
    // ends it.
    std::string_view profile_name{};
    // The ICC profile, still compressed (zlib, RFC 1950): the library never
    // decompresses it. Whoever decompresses it caps the size of the result:
    // a few compressed bytes can expand to a very large profile.
    std::span<const std::byte> compressed_profile{};
};

// The cHRM chunk, as stored: each value is a CIE 1931 x or y chromaticity
// times 100000 (PNG 3, section 11.3.2.1).
struct gltfx_png_chromaticities {
    std::uint32_t white_point_x = 0;
    std::uint32_t white_point_y = 0;
    std::uint32_t red_x = 0;
    std::uint32_t red_y = 0;
    std::uint32_t green_x = 0;
    std::uint32_t green_y = 0;
    std::uint32_t blue_x = 0;
    std::uint32_t blue_y = 0;
};

// sBIT as stored (PNG 3, section 11.3.2.4): how many bits of each sample
// were significant in the source. 0 for a channel the colour type does not
// have. In an indexed image, red, green and blue are those of the palette.
// No sample this library writes is rescaled by it: it rescales from the
// full bit depth.
struct gltfx_png_significant_bits {
    std::uint8_t gray = 0;
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    std::uint8_t alpha = 0;
};

// mDCV as stored (PNG 3, section 11.3.2.7). The scale is in each name,
// because it is not the scale of cHRM.
struct gltfx_png_mastering_display {
    std::uint16_t red_x_times_50000 = 0;
    std::uint16_t red_y_times_50000 = 0;
    std::uint16_t green_x_times_50000 = 0;
    std::uint16_t green_y_times_50000 = 0;
    std::uint16_t blue_x_times_50000 = 0;
    std::uint16_t blue_y_times_50000 = 0;
    std::uint16_t white_point_x_times_50000 = 0;
    std::uint16_t white_point_y_times_50000 = 0;
    // cd/m2 times 10000.
    std::uint32_t max_luminance_times_10000 = 0;
    std::uint32_t min_luminance_times_10000 = 0;
};

// cLLI as stored (PNG 3, section 11.3.2.8): cd/m2 times 10000; 0 means
// unknown, as PNG 3 says.
struct gltfx_png_content_light_level {
    std::uint32_t max_content_light_level_times_10000 = 0;
    std::uint32_t max_frame_average_light_level_times_10000 = 0;
};

// What the file declares about colour. LAYOUT IS THE CONTRACT, as for
// gltfx_png_info (image/png_info.hpp): fields are only added at the end.
struct gltfx_png_color {
    gltfx_png_color_chunk deciding_chunk = gltfx_png_color_chunk::none;
    gltfx_png_color_interpretation interpretation = gltfx_png_color_interpretation::srgb_assumed;
    // Each colour chunk that was kept, and what it holds. has_... false: the
    // chunk was absent or dropped, and the field after it stays zero.
    bool has_cicp = false;
    gltfx_png_cicp cicp{};
    bool has_iccp = false;
    gltfx_png_iccp iccp{};
    bool has_srgb = false;
    gltfx_png_rendering_intent srgb_rendering_intent = gltfx_png_rendering_intent::perceptual;
    bool has_gama = false;
    // gAMA as stored: the gamma times 100000 (PNG 3, section 11.3.2.2).
    std::uint32_t gamma_times_100000 = 0;
    bool has_chrm = false;
    gltfx_png_chromaticities chromaticities{};
    // sBIT, mDCV and cLLI, the same way. They decide nothing, and no pixel
    // this library writes depends on them.
    bool has_sbit = false;
    gltfx_png_significant_bits significant_bits{};
    bool has_mdcv = false;
    gltfx_png_mastering_display mastering_display{};
    bool has_clli = false;
    gltfx_png_content_light_level content_light_level{};
};

// Walks `file` (the whole PNG file) as THE CHUNK WALK of image/png_info.hpp
// says, and answers what it declares about colour. Reads `file` only during
// this call; the views in `iccp` point into `file` and are valid only while
// its bytes are. Refused exactly as the walk refuses. Memory, work and
// hostile bytes: as image/png_info.hpp says (WHATEVER THE BYTES).
// Proved by: png_color_test (which chunk decides, and what it declares).
[[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_png_color>
gltfx_png_read_color(std::span<const std::byte> file,
                     const gltfx_png_read_options &options = {}) noexcept;

} // namespace glintfx::image
