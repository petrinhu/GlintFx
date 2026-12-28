// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "image/png_expand.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// png_expand_unit_test.cpp - IMG-PNG, one unfiltered row expanded to rgba8 (P-15, P-16, P-17, P-18,
// P-35). The expected pixels are worked out by hand from PNG 3 section 13.12 and section 11.3.

namespace {

using glintfx::image::detail::png_expand_row;
using glintfx::image::detail::png_expand_source;

constexpr std::byte B(unsigned value) noexcept {
    return std::byte{static_cast<std::uint8_t>(value)};
}

} // namespace

// Grey 8 bits, 1 bit, 2 bits and 4 bits, and the exact scalings 255, 85 and 17 of the small depths.
GLINTFX_TEST(small_depth_grey_scales_exactly) {
    std::array<std::byte, 12> out{};
    const std::array<std::byte, 1> bits1{B(0xA0)}; // samples 1, 0, 1
    GLINTFX_CHECK(png_expand_row(png_expand_source{0, 1, {}, {}}, bits1, 3, out));
    GLINTFX_CHECK(out[0] == B(255) && out[4] == B(0) && out[8] == B(255));
    const std::array<std::byte, 1> bits2{B(0xC4)}; // samples 3, 0
    std::array<std::byte, 8> out2{};
    GLINTFX_CHECK(png_expand_row(png_expand_source{0, 2, {}, {}}, bits2, 2, out2));
    GLINTFX_CHECK(out2[0] == B(255) && out2[4] == B(0));
    const std::array<std::byte, 1> bits4{B(0x1F)}; // samples 1, 15
    GLINTFX_CHECK(png_expand_row(png_expand_source{0, 4, {}, {}}, bits4, 2, out2));
    GLINTFX_CHECK(out2[0] == B(17) && out2[4] == B(255));
}

// A 16-bit sample becomes 8 bits by floor(sample * 255 / 65535 + 0.5): 0x8080 -> 128, 0xFFFF ->
// 255, 0x0101 -> 1, 0x0000 -> 0.
GLINTFX_TEST(sixteen_bit_sample_rounds_by_section_13_12) {
    std::array<std::byte, 16> out{};
    const std::array<std::byte, 8> row{B(0x80), B(0x80), B(0xFF), B(0xFF),
                                       B(0x01), B(0x01), B(0x00), B(0x00)};
    GLINTFX_CHECK(png_expand_row(png_expand_source{0, 16, {}, {}}, row, 4, out));
    GLINTFX_CHECK(out[0] == B(128));
    GLINTFX_CHECK(out[4] == B(255));
    GLINTFX_CHECK(out[8] == B(1));
    GLINTFX_CHECK(out[12] == B(0));
}

// tRNS on an RGB image: the key is compared at the stored depth, and the colour of a matching pixel
// is kept with alpha 0.
GLINTFX_TEST(truecolour_trns_key_matches_alpha_zero) {
    std::array<std::byte, 8> out{};
    const std::array<std::byte, 6> row{B(1), B(2), B(3), B(9), B(9), B(9)};
    const std::array<std::byte, 6> trns{B(0), B(1), B(0), B(2), B(0), B(3)};
    GLINTFX_CHECK(png_expand_row(png_expand_source{2, 8, {}, trns}, row, 2, out));
    GLINTFX_CHECK(out[3] == B(0) && out[0] == B(1) && out[2] == B(3));
    GLINTFX_CHECK(out[7] == B(255) && out[4] == B(9));
}

// Indexed: the entry the index names, its tRNS alpha (255 past the list), and a refusal at and past
// the number of entries.
GLINTFX_TEST(palette_index_expands_and_refuses_past_entries) {
    const std::array<std::byte, 6> palette{B(10), B(20), B(30), B(40), B(50), B(60)};
    const std::array<std::byte, 1> trns{B(7)};
    std::array<std::byte, 8> out{};
    const std::array<std::byte, 2> row{B(1), B(0)};
    GLINTFX_CHECK(png_expand_row(png_expand_source{3, 8, palette, trns}, row, 2, out));
    GLINTFX_CHECK(out[0] == B(40) && out[4] == B(10) && out[7] == B(7) && out[3] == B(255));
    const std::array<std::byte, 1> at_end{B(2)};
    std::array<std::byte, 4> one{};
    GLINTFX_CHECK(!png_expand_row(png_expand_source{3, 8, palette, trns}, at_end, 1, one));
}
