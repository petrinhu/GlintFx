// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

// draw2d/texture_zero_fill.hpp - R2D-TEXTURE, fatia T6B-OPEN-PEAK, passo 1: the PURE cover of one
// texture level by rectangles written from one block of zeros, so the texture atlas starts
// transparent without making an image of its own size (texture_atlas.hpp, COST). No GL and no
// memory here: texture_zero_fill.cpp writes the rectangles, and the caller owns the block.
//
// THE COVER, for a level of `width` x `height` texels and a block of `block_texels` texels:
//   - the rectangles come in row order, and together they cover every texel of the level once;
//   - when the block holds a whole row or more, a rectangle takes `block_texels / width` whole rows
//     (the last one takes what is left of the rows);
//   - when the block holds less than a row, each row is cut into pieces of `block_texels` texels
//     (the last piece takes what is left of the row), one row per rectangle;
//   - every rectangle holds at most `block_texels` texels, so the block is never read past its end.
// A zero block size, or a zero side, covers nothing (the count is zero), and the caller refuses it.
namespace glintfx::draw2d {

// One rectangle of a level, in texels, from its top-left corner.
struct zero_fill_rect {
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

// How many rectangles cover a level of this size from a block of this many texels.
[[nodiscard]] std::size_t zero_fill_rect_count(std::uint32_t width, std::uint32_t height,
                                               std::size_t block_texels) noexcept;

// Rectangle `index` of those zero_fill_rect_count() gives, in row order. A zero rectangle when the
// index is out of range.
[[nodiscard]] zero_fill_rect zero_fill_rect_at(std::uint32_t width, std::uint32_t height,
                                               std::size_t block_texels,
                                               std::size_t index) noexcept;

} // namespace glintfx::draw2d
