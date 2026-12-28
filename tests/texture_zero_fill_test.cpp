// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "draw2d/texture_zero_fill.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// texture_zero_fill_test.cpp - R2D-TEXTURE, fatia T6B-OPEN-PEAK, passo 1
// (draw2d/texture_zero_fill.hpp; GODS_LAWS.md GL-17, GL-20). The cover of one texture level from a
// block of zeros, pure: no GL, no memory. Every expected rectangle is a literal worked out by hand
// from the rule written in texture_zero_fill.hpp, never read back from the program. The count of
// rectangles is checked before the rectangles themselves, so a wrong count cannot hide behind a
// right first rectangle.

namespace {

using glintfx::draw2d::zero_fill_rect;
using glintfx::draw2d::zero_fill_rect_at;
using glintfx::draw2d::zero_fill_rect_count;

[[nodiscard]] bool same_rect(const zero_fill_rect &a, const zero_fill_rect &b) noexcept {
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

// The count, then each rectangle in row order, against a literal list.
template <std::size_t N>
void check_cover(std::uint32_t width, std::uint32_t height, std::size_t block,
                 const std::array<zero_fill_rect, N> &expected) {
    GLINTFX_CHECK(zero_fill_rect_count(width, height, block) == N);
    for (std::size_t i = 0; i < N; ++i) {
        GLINTFX_CHECK(same_rect(zero_fill_rect_at(width, height, block, i), expected[i]));
    }
}

} // namespace

// A block smaller than a row: each row is cut into pieces of 2 texels, one row per rectangle.
GLINTFX_TEST(zero_fill_block_smaller_than_a_row_cuts_each_row) {
    check_cover<6>(4, 3, 2,
                   {zero_fill_rect{0, 0, 2, 1}, zero_fill_rect{2, 0, 2, 1},
                    zero_fill_rect{0, 1, 2, 1}, zero_fill_rect{2, 1, 2, 1},
                    zero_fill_rect{0, 2, 2, 1}, zero_fill_rect{2, 2, 2, 1}});
}

// A block of exactly one row: one rectangle of 4 x 1 per row.
GLINTFX_TEST(zero_fill_block_of_one_row_gives_one_rectangle_per_row) {
    check_cover<3>(
        4, 3, 4,
        {zero_fill_rect{0, 0, 4, 1}, zero_fill_rect{0, 1, 4, 1}, zero_fill_rect{0, 2, 4, 1}});
}

// A block of two rows: a rectangle of 4 x 2, then the last row alone as 4 x 1.
GLINTFX_TEST(zero_fill_block_of_two_rows_gives_two_rows_then_the_rest) {
    check_cover<2>(4, 3, 8, {zero_fill_rect{0, 0, 4, 2}, zero_fill_rect{0, 2, 4, 1}});
}

// A block of twelve texels or more holds the whole level: one rectangle of 4 x 3.
GLINTFX_TEST(zero_fill_block_of_twelve_texels_gives_one_rectangle) {
    check_cover<1>(4, 3, 12, {zero_fill_rect{0, 0, 4, 3}});
    check_cover<1>(4, 3, 100, {zero_fill_rect{0, 0, 4, 3}});
}

// A level of one texel is one rectangle of 1 x 1, whatever the block.
GLINTFX_TEST(zero_fill_one_texel_level_is_one_rectangle) {
    check_cover<1>(1, 1, 1, {zero_fill_rect{0, 0, 1, 1}});
    check_cover<1>(1, 1, 5, {zero_fill_rect{0, 0, 1, 1}});
}

// An index past the count gives the zero rectangle, and a block or a side of zero covers nothing.
GLINTFX_TEST(zero_fill_out_of_range_and_empty_inputs_cover_nothing) {
    GLINTFX_CHECK(zero_fill_rect_count(4, 3, 4) == 3);
    const zero_fill_rect past = zero_fill_rect_at(4, 3, 4, 3);
    GLINTFX_CHECK(past.width == 0 && past.height == 0);
    GLINTFX_CHECK(zero_fill_rect_count(4, 3, 0) == 0);
    GLINTFX_CHECK(zero_fill_rect_count(0, 3, 4) == 0);
}

// Every texel of every level is covered exactly once, by rectangles that lie inside the level and
// hold no more texels than the block: the grids of 5 x 7, 16 x 16 and 300 x 2 for blocks of 1, 3,
// 16 and 64 texels.
GLINTFX_TEST(zero_fill_covers_every_texel_exactly_once) {
    const std::array<std::array<std::uint32_t, 2>, 3> levels{{{5, 7}, {16, 16}, {300, 2}}};
    const std::array<std::size_t, 4> blocks{1, 3, 16, 64};
    for (const auto &level : levels) {
        for (const std::size_t block : blocks) {
            const std::uint32_t width = level[0];
            const std::uint32_t height = level[1];
            std::vector<std::uint32_t> grid(std::size_t{width} * height, 0U);
            const std::size_t count = zero_fill_rect_count(width, height, block);
            for (std::size_t i = 0; i < count; ++i) {
                const zero_fill_rect r = zero_fill_rect_at(width, height, block, i);
                GLINTFX_CHECK(r.width > 0 && r.height > 0);
                GLINTFX_CHECK(r.x + r.width <= width && r.y + r.height <= height);
                GLINTFX_CHECK(std::size_t{r.width} * r.height <= block);
                for (std::uint32_t y = r.y; y < r.y + r.height; ++y) {
                    for (std::uint32_t x = r.x; x < r.x + r.width; ++x) {
                        ++grid[std::size_t{y} * width + x];
                    }
                }
            }
            for (const std::uint32_t hits : grid) {
                GLINTFX_CHECK(hits == 1U);
            }
        }
    }
}
