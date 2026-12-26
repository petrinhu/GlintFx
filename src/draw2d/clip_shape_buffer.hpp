// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "draw2d/clip_shape.hpp"

// draw2d/clip_shape_buffer.hpp - R2D-CLIP-SHAPE, slice F3a: the CPU side of the uniform block that
// carries one chain of shapes to the card. No GL, no exception, no allocation: the block is a value
// the caller owns. Internal, not frozen ABI.
//
// THE BLOCK (std140, GLSL 330 core). A header of one ivec4 (the count of shapes in the chain, the
// rest is padding) followed by 64 shapes of 64 bytes each: 16 + 64 * 64 = 4112 bytes, under the
// 16 KiB minimum of GL_MAX_UNIFORM_BLOCK_SIZE that GL 3.3 guarantees. A chain is packed from the
// start of the block; the rest is not read by the shader.
//
// THE SHAPE IN THE BLOCK. Each shape is written in its own centred frame, already FITTED (CSS) and
// REDUCED to the surface (clip_shape_reduce_for_surface), so every number sent to the card is
// bounded by the surface plus a margin. Four vec4 per shape:
//   a: centre x, centre y, half width, half height
//   b: cos(turn), sin(turn), hard (1 for a hard edge, 0 for a smooth one), padding
//   c: top_left rx, top_left ry, top_right rx, top_right ry
//   d: bottom_right rx, bottom_right ry, bottom_left rx, bottom_left ry
// The turn is the one of clip_shape.hpp: a local point (lx, ly) lands at R(turn) * (lx, ly).
//
// REFUSAL. clip_block_fill() refuses the WHOLE chain, and writes nothing usable, when the chain
// has more than 64 shapes, when a shape is not valid, or when a shape cannot be reduced to the
// surface. The caller then draws under the EMPTY clip: a refused shape paints nothing (fail
// closed).

namespace glintfx::draw2d {

inline constexpr std::size_t k_clip_block_shapes = 64;

struct alignas(16) clip_block_shape {
    float centre_x = 0.0F;
    float centre_y = 0.0F;
    float half_w = 0.0F;
    float half_h = 0.0F;
    float cos_turn = 1.0F;
    float sin_turn = 0.0F;
    float hard = 0.0F;
    float pad_b = 0.0F;
    float top_left_rx = 0.0F;
    float top_left_ry = 0.0F;
    float top_right_rx = 0.0F;
    float top_right_ry = 0.0F;
    float bottom_right_rx = 0.0F;
    float bottom_right_ry = 0.0F;
    float bottom_left_rx = 0.0F;
    float bottom_left_ry = 0.0F;
};

struct alignas(16) clip_block {
    std::int32_t count = 0;
    std::int32_t pad_header[3] = {0, 0, 0};
    clip_block_shape shapes[k_clip_block_shapes]{};
};

static_assert(sizeof(clip_block_shape) == 64, "a std140 shape is four vec4");
static_assert(sizeof(clip_block) == 16 + 64 * 64, "the block is the header plus 64 shapes");
static_assert(offsetof(clip_block, shapes) == 16, "the shapes follow the one ivec4 header");

// Packs `chain` (in push order) into `out`, the shapes fitted and reduced to a surface of
// surface_w x surface_h pixels. Returns false, with out.count set to 0, on any refusal above.
[[nodiscard]] bool clip_block_fill(std::span<const clip_shape> chain, double surface_w,
                                   double surface_h, clip_block &out) noexcept;

} // namespace glintfx::draw2d
