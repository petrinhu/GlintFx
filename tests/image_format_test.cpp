// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "image/png_format.hpp"

// image_format_test.cpp - IMG-MODULES (TODO.md), TDD red/green for the
// format constants of src/image/png_format.hpp. Each expected value is
// transcribed again from the PNG Specification, Third Edition
// (https://www.w3.org/TR/png-3/), with the section beside it. None of them
// is copied from the header under test.

// PNG 3 section 5.2: "89 50 4E 47 0D 0A 1A 0A" (decimal 137 80 78 71 13 10
// 26 10).
GLINTFX_TEST(png_signature_bytes_match_png3_section_5_2) {
    constexpr std::array<std::uint8_t, 8> expected{137, 80, 78, 71, 13, 10, 26, 10};
    const auto &actual = glintfx::image::detail::k_png_signature;
    GLINTFX_CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        GLINTFX_CHECK_EQ(actual[i], expected[i]);
    }
}

// PNG 3 section 5.3: chunk Length "shall not exceed 2^31-1 bytes".
GLINTFX_TEST(png_chunk_length_max_is_2_pow_31_minus_1) {
    GLINTFX_CHECK_EQ(glintfx::image::detail::k_png_chunk_length_max,
                     static_cast<std::uint32_t>(2147483647U));
}

// PNG 3 section 11.2.1: the IHDR fields (Width 4, Height 4, Bit depth 1,
// Colour type 1, Compression 1, Filter 1, Interlace 1) sum to 13 bytes.
GLINTFX_TEST(png_ihdr_data_length_is_13) {
    GLINTFX_CHECK_EQ(glintfx::image::detail::k_png_ihdr_length, static_cast<std::uint32_t>(13));
}

// PNG 3 section 11.2.1 and section 3 (integer type "range 0 to 2^31-1"):
// width and height are at most 2^31-1.
GLINTFX_TEST(png_dimension_max_is_2_pow_31_minus_1) {
    GLINTFX_CHECK_EQ(glintfx::image::detail::k_png_dimension_max,
                     static_cast<std::uint32_t>(2147483647U));
}

// PNG 3 section 11.2.2: "The PLTE chunk contains from 1 to 256 palette
// entries".
GLINTFX_TEST(png_palette_entries_max_is_256) {
    GLINTFX_CHECK_EQ(glintfx::image::detail::k_png_palette_entries_max,
                     static_cast<std::size_t>(256));
}
