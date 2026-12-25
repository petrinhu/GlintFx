// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// png_format.hpp - IMG-MODULES (TODO.md): the format constants of the PNG
// file format, from the PNG Specification, Third Edition (W3C). Internal to
// the library: this header is not installed and has no code, only numbers
// transcribed from the specification and checked by tests/image_format_test.
// The public PNG API (IMG-PNG-API) and the chunk parser (IMG-PNG-CHUNKS) come
// in later slices; they will decide what is exposed.

namespace glintfx::image::detail {

// PNG 3 section 5.2: the signature is "89 50 4E 47 0D 0A 1A 0A", which is
// decimal 137 80 78 71 13 10 26 10.
inline constexpr std::array<std::uint8_t, 8> k_png_signature{137, 80, 78, 71, 13, 10, 26, 10};

// PNG 3 section 5.3: a chunk Length "shall not exceed 2^31-1 bytes".
inline constexpr std::uint32_t k_png_chunk_length_max = 2147483647U;

// PNG 3 section 11.2.1: the IHDR data is Width (4), Height (4), Bit depth (1),
// Colour type (1), Compression method (1), Filter method (1) and Interlace
// method (1), 13 bytes in all.
inline constexpr std::uint32_t k_png_ihdr_length = 13;

// PNG 3 section 11.2.1 with the integer type of section 3 ("range 0 to
// 2^31-1"): the largest width or height.
inline constexpr std::uint32_t k_png_dimension_max = 2147483647U;

// PNG 3 section 11.2.2: "The PLTE chunk contains from 1 to 256 palette
// entries".
inline constexpr std::size_t k_png_palette_entries_max = 256;

// The chunk length ceiling is the 2^31-1 of section 5.3 written as a bit mask.
static_assert(k_png_chunk_length_max == (1U << 31) - 1U);

} // namespace glintfx::image::detail
