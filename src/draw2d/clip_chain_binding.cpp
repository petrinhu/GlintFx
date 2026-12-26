// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_chain_binding.hpp"

#include "draw2d/clip_block_binding.hpp"
#include "draw2d/clip_shape_buffer.hpp"

// draw2d/clip_chain_binding.cpp - R2D-CLIP-SHAPE, slice F3b5: the binding cursor of the clip block.
// The GL enum is the one of the GL 3.3 specification, kept local as the rest of draw2d does it.
namespace glintfx::draw2d {

namespace {

constexpr render::GLenum k_gl_uniform_buffer = 0x8A11; // GL_UNIFORM_BUFFER

} // namespace

bool bind_clip_chain(const render::gl_function_table &gl, clip_chain_cursor &cursor,
                     render::GLuint buffer, std::uint32_t offset) noexcept {
    if (cursor.bound && cursor.buffer == buffer && cursor.offset == offset) {
        return false;
    }
    gl.glBindBufferRange(k_gl_uniform_buffer, k_clip_block_binding_point, buffer,
                         static_cast<render::GLintptr>(offset),
                         static_cast<render::GLsizeiptr>(sizeof(clip_block)));
    cursor.buffer = buffer;
    cursor.offset = offset;
    cursor.bound = true;
    return true;
}

void release_clip_chain(const render::gl_function_table &gl, clip_chain_cursor &cursor) noexcept {
    gl.glBindBufferBase(k_gl_uniform_buffer, k_clip_block_binding_point, 0);
    cursor = clip_chain_cursor{};
}

} // namespace glintfx::draw2d
