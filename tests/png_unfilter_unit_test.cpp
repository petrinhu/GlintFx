// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>

#include "image/png_unfilter.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// png_unfilter_unit_test.cpp - IMG-PNG, the five PNG row filters (PNG 3, section 9.2). The expected
// rows are worked out by hand here, from the formulas, never read back from the library.

namespace {

using glintfx::image::detail::png_unfilter_row;

}

// Each filter reversed on a row of raw bytes, against a prior row of 10, 20, 30.
GLINTFX_TEST(five_filters_reverse_each_byte) {
    const std::array<std::byte, 3> prior{std::byte{10}, std::byte{20}, std::byte{30}};
    const std::array<std::byte, 3> raw{std::byte{1}, std::byte{1}, std::byte{1}};
    // None: the raw row is the row.
    std::array<std::byte, 3> row = raw;
    GLINTFX_CHECK(png_unfilter_row(0, 1, row, prior));
    GLINTFX_CHECK(row[0] == std::byte{1} && row[2] == std::byte{1});
    // Sub: recon[i] = raw[i] + recon[i-1] -> 1, 2, 3 (bpp 1).
    row = raw;
    GLINTFX_CHECK(png_unfilter_row(1, 1, row, prior));
    GLINTFX_CHECK(row[0] == std::byte{1} && row[1] == std::byte{2} && row[2] == std::byte{3});
    // Up: recon[i] = raw[i] + prior[i] -> 11, 21, 31.
    row = raw;
    GLINTFX_CHECK(png_unfilter_row(2, 1, row, prior));
    GLINTFX_CHECK(row[0] == std::byte{11} && row[1] == std::byte{21} && row[2] == std::byte{31});
    // Average: recon[i] = raw[i] + floor((left + prior[i]) / 2) -> 6, 14, 23.
    row = raw;
    GLINTFX_CHECK(png_unfilter_row(3, 1, row, prior));
    GLINTFX_CHECK(row[0] == std::byte{6} && row[1] == std::byte{14} && row[2] == std::byte{23});
    // Paeth: the predictor picks left, up or upper-left by distance -> 11, 21, 31.
    row = raw;
    GLINTFX_CHECK(png_unfilter_row(4, 1, row, prior));
    GLINTFX_CHECK(row[0] == std::byte{11} && row[1] == std::byte{21} && row[2] == std::byte{31});
}

// A filter type above 4 is refused, and a sub filter with 2 bytes per pixel looks back 2 bytes.
GLINTFX_TEST(filter_type_above_four_refused_and_bpp_two_sub) {
    const std::array<std::byte, 4> prior{};
    std::array<std::byte, 4> row{std::byte{1}, std::byte{2}, std::byte{1}, std::byte{2}};
    GLINTFX_CHECK(!png_unfilter_row(5, 1, row, prior));
    GLINTFX_CHECK(png_unfilter_row(1, 2, row, prior));
    GLINTFX_CHECK(row[2] == std::byte{2} && row[3] == std::byte{4});
}
