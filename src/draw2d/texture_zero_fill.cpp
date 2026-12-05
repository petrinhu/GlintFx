// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/texture_zero_fill.hpp"

#include <algorithm>

// draw2d/texture_zero_fill.cpp - R2D-TEXTURE, fatia T6B-OPEN-PEAK, passo 1: the cover of one level,
// the arithmetic texture_zero_fill.hpp states. Two shapes, chosen by the block against one row:
// a block of a row or more takes whole rows per rectangle; a smaller block cuts each row into
// pieces. No allocation and no exception: the functions are noexcept and read only their inputs.
namespace glintfx::draw2d {

namespace {

// Whole rows a rectangle takes when the block holds a row or more (at least one).
[[nodiscard]] std::size_t rows_per_rectangle(std::uint32_t width, std::size_t block) noexcept {
    return block / std::size_t{width};
}

// Pieces a row is cut into when the block holds less than a row (at least one).
[[nodiscard]] std::size_t pieces_per_row(std::uint32_t width, std::size_t block) noexcept {
    const std::size_t side = std::size_t{width};
    return (side + block - 1U) / block;
}

[[nodiscard]] zero_fill_rect whole_rows_rect(std::uint32_t width, std::uint32_t height,
                                             std::size_t rows, std::size_t index) noexcept {
    const std::size_t top = index * rows;
    const std::size_t left = std::size_t{height} - top;
    return zero_fill_rect{0U, static_cast<std::uint32_t>(top), width,
                          static_cast<std::uint32_t>(std::min(rows, left))};
}

[[nodiscard]] zero_fill_rect row_piece_rect(std::uint32_t width, std::size_t block,
                                            std::size_t index) noexcept {
    const std::size_t pieces = pieces_per_row(width, block);
    const std::size_t row = index / pieces;
    const std::size_t start = (index % pieces) * block;
    const std::size_t left = std::size_t{width} - start;
    return zero_fill_rect{static_cast<std::uint32_t>(start), static_cast<std::uint32_t>(row),
                          static_cast<std::uint32_t>(std::min(block, left)), 1U};
}

} // namespace

std::size_t zero_fill_rect_count(std::uint32_t width, std::uint32_t height,
                                 std::size_t block_texels) noexcept {
    if (width == 0U || height == 0U || block_texels == 0U) {
        return 0U;
    }
    if (block_texels >= std::size_t{width}) {
        const std::size_t rows = rows_per_rectangle(width, block_texels);
        return (std::size_t{height} + rows - 1U) / rows;
    }
    return std::size_t{height} * pieces_per_row(width, block_texels);
}

zero_fill_rect zero_fill_rect_at(std::uint32_t width, std::uint32_t height,
                                 std::size_t block_texels, std::size_t index) noexcept {
    if (index >= zero_fill_rect_count(width, height, block_texels)) {
        return zero_fill_rect{};
    }
    if (block_texels >= std::size_t{width}) {
        return whole_rows_rect(width, height, rows_per_rectangle(width, block_texels), index);
    }
    return row_piece_rect(width, block_texels, index);
}

} // namespace glintfx::draw2d
