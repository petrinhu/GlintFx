// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "gl_functions.hpp"

// draw2d/clip_block_binding.hpp - R2D-CLIP-SHAPE, slice F3b1: the GL side of the clip block. It
// finds the uniform block `clip_block` of a linked program, binds it to the binding point 0,
// creates the uniform buffer and reads the offset alignment once. Internal, not frozen ABI.
//
// THE OFFSET. Each chain of the buffer starts at an offset that is a multiple of the alignment the
// driver reports (GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT). The alignment is NOT assumed to be a power
// of two: aligned_offset() rounds up to the next multiple of any positive alignment.
//
// REFUSAL. Each refusal deletes every GL object it made, so no buffer is left alive, and says why:
//   - block_missing: the program has no uniform block named `clip_block` (GL_INVALID_INDEX);
//   - alignment_invalid: the driver reports an alignment of zero or less.
// The context must be current. The caller decides what a refusal means (the program is not built).

namespace glintfx::draw2d {

inline constexpr std::uint32_t k_clip_block_binding_point = 0;

enum class clip_block_refusal : std::uint8_t {
    none = 0,
    block_missing = 1,
    alignment_invalid = 2,
    no_owner_buffer = 3, // bind_shared_clip_block() was given a binding with no buffer
};

struct clip_block_binding {
    std::uint32_t buffer = 0;
    std::int32_t offset_alignment = 0;
    clip_block_refusal refusal = clip_block_refusal::none;
};

// Rounds `offset` up to the next multiple of `alignment`. A non-positive alignment returns
// `offset`.
[[nodiscard]] std::uint64_t aligned_offset(std::uint64_t offset, std::int32_t alignment) noexcept;

// Binds the clip block of `program`, creates its uniform buffer and reads the alignment. On a
// refusal `buffer` is 0 and every object made on the way is deleted.
[[nodiscard]] clip_block_binding bind_clip_block(const render::gl_function_table &gl,
                                                 std::uint32_t program) noexcept;

// Binds the clip block of `program` to point 0 WITHOUT a buffer: the buffer is the one of `owner`,
// the binding of the clip program of the same renderer (R2D-CLIP-SHAPE F3). Creates nothing and
// reads nothing. The result takes the owner's alignment and its `buffer` stays 0, so
// destroy_clip_block_binding() deletes nothing. A refusal is block_missing, or no_owner_buffer when
// `owner` has no buffer. The owner must outlive the program that uses this binding.
[[nodiscard]] clip_block_binding bind_shared_clip_block(const render::gl_function_table &gl,
                                                        std::uint32_t program,
                                                        const clip_block_binding &owner) noexcept;

// Deletes the buffer (harmless on an empty binding) and empties the binding.
void destroy_clip_block_binding(const render::gl_function_table &gl,
                                clip_block_binding &binding) noexcept;

} // namespace glintfx::draw2d
