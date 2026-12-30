// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_block_binding.hpp"

#include "draw2d/clip_shape_buffer.hpp"

// draw2d/clip_block_binding.cpp - R2D-CLIP-SHAPE, slice F3b1: the GL side of the clip block. The GL
// enums are the ones of the GL 3.3 specification; they are kept local, as the rest of draw2d does.
namespace glintfx::draw2d {

namespace {

using render::GLenum;
using render::GLint;
using render::GLuint;

constexpr GLenum k_gl_uniform_buffer = 0x8A11; // GL_UNIFORM_BUFFER
constexpr GLenum k_gl_uniform_buffer_offset_alignment =
    0x8A34;                                        // GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT
constexpr GLenum k_gl_dynamic_draw = 0x88E8;       // GL_DYNAMIC_DRAW
constexpr GLuint k_gl_invalid_index = 0xFFFFFFFFU; // GL_INVALID_INDEX
constexpr render::GLchar k_block_name[] = "clip_block";

// Creates the buffer, binds it and reads the alignment. Returns the alignment, or 0 when the driver
// reports one that is not positive; the buffer is then already deleted.
std::int32_t make_buffer(const render::gl_function_table &gl, GLuint &buffer) noexcept {
    gl.glGenBuffers(1, &buffer);
    gl.glBindBuffer(k_gl_uniform_buffer, buffer);
    GLint alignment = 0;
    gl.glGetIntegerv(k_gl_uniform_buffer_offset_alignment, &alignment);
    if (alignment <= 0) {
        gl.glBindBuffer(k_gl_uniform_buffer, 0);
        gl.glDeleteBuffers(1, &buffer);
        buffer = 0;
        return 0;
    }
    gl.glBufferData(k_gl_uniform_buffer, static_cast<render::GLsizeiptr>(sizeof(clip_block)),
                    nullptr, k_gl_dynamic_draw);
    gl.glBindBuffer(k_gl_uniform_buffer, 0);
    return alignment;
}

} // namespace

std::uint64_t aligned_offset(std::uint64_t offset, std::int32_t alignment) noexcept {
    if (alignment <= 0) {
        return offset;
    }
    const auto step = static_cast<std::uint64_t>(alignment);
    return (offset + step - 1) / step * step;
}

clip_block_binding bind_clip_block(const render::gl_function_table &gl,
                                   std::uint32_t program) noexcept {
    clip_block_binding result;
    const GLuint index = gl.glGetUniformBlockIndex(program, k_block_name);
    if (index == k_gl_invalid_index) {
        result.refusal = clip_block_refusal::block_missing;
        return result;
    }
    gl.glUniformBlockBinding(program, index, k_clip_block_binding_point);
    GLuint buffer = 0;
    const std::int32_t alignment = make_buffer(gl, buffer);
    if (alignment <= 0) {
        result.refusal = clip_block_refusal::alignment_invalid;
        return result;
    }
    result.buffer = buffer;
    result.offset_alignment = alignment;
    return result;
}

clip_block_binding bind_shared_clip_block(const render::gl_function_table &gl,
                                          std::uint32_t program,
                                          const clip_block_binding &owner) noexcept {
    clip_block_binding result;
    if (owner.buffer == 0) {
        result.refusal = clip_block_refusal::no_owner_buffer;
        return result;
    }
    const GLuint index = gl.glGetUniformBlockIndex(program, k_block_name);
    if (index == k_gl_invalid_index) {
        result.refusal = clip_block_refusal::block_missing;
        return result;
    }
    gl.glUniformBlockBinding(program, index, k_clip_block_binding_point);
    result.offset_alignment = owner.offset_alignment;
    return result;
}

void destroy_clip_block_binding(const render::gl_function_table &gl,
                                clip_block_binding &binding) noexcept {
    if (binding.buffer != 0) {
        gl.glDeleteBuffers(1, &binding.buffer);
    }
    binding = clip_block_binding{};
}

} // namespace glintfx::draw2d
