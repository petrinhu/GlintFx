// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/texture_zero_fill.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "gl_functions.hpp"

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

// The GL enumerators of gl.xml this piece uses: the 2D target, RGBA texels of unsigned bytes.
constexpr glintfx::render::GLenum k_gl_texture_2d = 0x0DE1;
constexpr glintfx::render::GLenum k_gl_rgba = 0x1908;
constexpr glintfx::render::GLenum k_gl_unsigned_byte = 0x1401;
constexpr std::size_t k_zero_fill_texel_bytes = 4;

// One rectangle as the card receives it: the level, its place, and the block its bytes come from.
void write_zero_fill_rect(const glintfx::render::gl_function_table &gl,
                          const zero_fill_target &target, const zero_fill_rect &rect) noexcept {
    gl.glTexSubImage2D(k_gl_texture_2d, static_cast<glintfx::render::GLint>(target.level),
                       static_cast<glintfx::render::GLint>(rect.x),
                       static_cast<glintfx::render::GLint>(rect.y),
                       static_cast<glintfx::render::GLsizei>(rect.width),
                       static_cast<glintfx::render::GLsizei>(rect.height), k_gl_rgba,
                       k_gl_unsigned_byte, target.block.data());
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

void write_zero_fill(const glintfx::render::gl_function_table &gl,
                     const zero_fill_target &target) noexcept {
    const std::size_t block_texels = target.block.size() / k_zero_fill_texel_bytes;
    const std::size_t count = zero_fill_rect_count(target.width, target.height, block_texels);
    for (std::size_t index = 0; index < count; ++index) {
        write_zero_fill_rect(gl, target,
                             zero_fill_rect_at(target.width, target.height, block_texels, index));
    }
}

} // namespace glintfx::draw2d
