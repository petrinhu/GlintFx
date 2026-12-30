// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "gl_functions.hpp"

// draw2d/clip_chain_binding.hpp - R2D-CLIP-SHAPE, slice F3b5 (CTO decision 26/12 03:07, option
// (b)): the binding of the clip block to the point 0 of the uniform buffer, run by run. Internal,
// not frozen ABI.
//
// THE RULE. A run whose chain is at an offset binds the clip block there with glBindBufferRange, of
// sizeof(clip_block) bytes, always the whole block. A run whose chain is the SAME as the one GL
// holds binds nothing: the cursor remembers the buffer and the offset, so a chain in sequence is
// bound once. The end of a frame that had a shape releases point 0 with glBindBufferBase to no
// buffer, so the closed state list finds the point empty again.
//
// The context must be current. The buffer must hold the segment payload (clip_chain_segment.hpp).

namespace glintfx::draw2d {

struct clip_chain_cursor {
    render::GLuint buffer = 0;
    std::uint32_t offset = 0;
    bool bound = false;
};

// Binds the clip block at `offset` of `buffer` to point 0, unless GL already holds that binding.
// Returns true when it made the glBindBufferRange call.
[[nodiscard]] bool bind_clip_chain(const render::gl_function_table &gl, clip_chain_cursor &cursor,
                                   render::GLuint buffer, std::uint32_t offset) noexcept;

// Leaves point 0 with no buffer and forgets the cursor; the next bind calls GL again.
void release_clip_chain(const render::gl_function_table &gl, clip_chain_cursor &cursor) noexcept;

} // namespace glintfx::draw2d
