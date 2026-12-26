// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>

#include "draw2d/clip_block_binding.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_block_binding_test.cpp - R2D-CLIP-SHAPE, slice F3b1: the GL side of the clip block, through
// a table of fakes. Every expected value is a literal taken from the GL specification or from the
// geometry of the case, never from the binding code (GL-20). The fake driver counts what it made
// and what was deleted, so a refusal is proved by an empty ledger, not by the return value alone.

namespace {

using glintfx::draw2d::aligned_offset;
using glintfx::draw2d::bind_clip_block;
using glintfx::draw2d::clip_block_binding;
using glintfx::draw2d::clip_block_refusal;
using glintfx::draw2d::destroy_clip_block_binding;
using glintfx::render::gl_function_table;
using glintfx::render::GLchar;
using glintfx::render::GLenum;
using glintfx::render::GLint;
using glintfx::render::GLsizei;
using glintfx::render::GLsizeiptr;
using glintfx::render::GLuint;

constexpr GLenum k_gl_uniform_buffer = 0x8A11; // GL_UNIFORM_BUFFER
constexpr GLenum k_gl_uniform_buffer_offset_alignment =
    0x8A34;                                        // GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT
constexpr GLuint k_gl_invalid_index = 0xFFFFFFFFU; // GL_INVALID_INDEX
constexpr GLuint k_program = 5;
constexpr GLuint k_block_index = 3;
constexpr GLuint k_first_buffer_name = 41;

// What the fake driver does and what it saw.
struct fake_driver {
    bool block_present = true;
    GLint alignment = 256;
    GLuint created = 0;
    GLuint deleted = 0;
    GLuint block_bound_program = 0;
    GLuint block_bound_index = 0;
    GLuint block_bound_point = 0xFFFFFFFFU;
    GLuint last_bound_buffer = 0;
    GLenum last_bound_target = 0;
    GLsizeiptr last_size = -1;
};

fake_driver driver;

void reset_driver() { driver = fake_driver{}; }

GLuint GLINTFX_GL_APIENTRY fake_get_uniform_block_index(GLuint, const GLchar *name) {
    (void)name;
    return driver.block_present ? k_block_index : k_gl_invalid_index;
}

void GLINTFX_GL_APIENTRY fake_uniform_block_binding(GLuint program, GLuint index, GLuint point) {
    driver.block_bound_program = program;
    driver.block_bound_index = index;
    driver.block_bound_point = point;
}

void GLINTFX_GL_APIENTRY fake_gen_buffers(GLsizei n, GLuint *buffers) {
    for (GLsizei i = 0; i < n; ++i) {
        buffers[i] = k_first_buffer_name + driver.created;
        ++driver.created;
    }
}

void GLINTFX_GL_APIENTRY fake_delete_buffers(GLsizei n, const GLuint *buffers) {
    (void)buffers;
    driver.deleted += static_cast<GLuint>(n);
}

void GLINTFX_GL_APIENTRY fake_bind_buffer(GLenum target, GLuint buffer) {
    driver.last_bound_target = target;
    driver.last_bound_buffer = buffer;
}

void GLINTFX_GL_APIENTRY fake_buffer_data(GLenum target, GLsizeiptr size, const void *data,
                                          GLenum usage) {
    (void)data;
    (void)usage;
    driver.last_bound_target = target;
    driver.last_size = size;
}

void GLINTFX_GL_APIENTRY fake_get_integerv(GLenum pname, GLint *params) {
    if (pname == k_gl_uniform_buffer_offset_alignment) {
        *params = driver.alignment;
    }
}

gl_function_table fake_table() {
    gl_function_table table;
    table.glGetUniformBlockIndex = &fake_get_uniform_block_index;
    table.glUniformBlockBinding = &fake_uniform_block_binding;
    table.glGenBuffers = &fake_gen_buffers;
    table.glDeleteBuffers = &fake_delete_buffers;
    table.glBindBuffer = &fake_bind_buffer;
    table.glBufferData = &fake_buffer_data;
    table.glGetIntegerv = &fake_get_integerv;
    return table;
}

// --- The offset rounds up to a multiple of ANY positive alignment, power of two or not. ---

void offset_rounds_up_to_any_positive_alignment() {
    GLINTFX_CHECK(aligned_offset(0, 256) == 0);
    GLINTFX_CHECK(aligned_offset(4112, 256) == 4352); // 4112 = 16 * 257; next multiple of 256
    GLINTFX_CHECK(aligned_offset(100, 48) == 144);    // 48 is not a power of two; 3 * 48 = 144
    GLINTFX_CHECK(aligned_offset(96, 48) == 96);
    GLINTFX_CHECK(aligned_offset(7, 0) == 7); // a non-positive alignment is no rounding
}

// --- Success: the block is bound to point 0, one buffer is made, the alignment is the driver's.
// ---

void binds_the_block_and_makes_one_buffer() {
    reset_driver();
    gl_function_table gl = fake_table();
    clip_block_binding b = bind_clip_block(gl, k_program);
    GLINTFX_CHECK(b.refusal == clip_block_refusal::none);
    GLINTFX_CHECK(b.buffer == k_first_buffer_name);
    GLINTFX_CHECK(b.offset_alignment == 256);
    GLINTFX_CHECK(driver.block_bound_program == k_program);
    GLINTFX_CHECK(driver.block_bound_index == k_block_index);
    GLINTFX_CHECK(driver.block_bound_point == 0);
    GLINTFX_CHECK(driver.created == 1);
    GLINTFX_CHECK(driver.deleted == 0);
    GLINTFX_CHECK(driver.last_size == 4112); // the whole block, the header plus 64 shapes
}

// --- Refusal: no block of that name. Nothing is made, nothing is left. ---

void refuses_a_program_without_the_block() {
    reset_driver();
    driver.block_present = false;
    gl_function_table gl = fake_table();
    clip_block_binding b = bind_clip_block(gl, k_program);
    GLINTFX_CHECK(b.refusal == clip_block_refusal::block_missing);
    GLINTFX_CHECK(b.buffer == 0);
    GLINTFX_CHECK(driver.created == 0);
    GLINTFX_CHECK(driver.deleted == 0);
}

// --- Refusal: an alignment of zero. The buffer made on the way is deleted: nothing is left alive.
// ---

void refuses_a_zero_alignment_and_deletes_its_buffer() {
    reset_driver();
    driver.alignment = 0;
    gl_function_table gl = fake_table();
    clip_block_binding b = bind_clip_block(gl, k_program);
    GLINTFX_CHECK(b.refusal == clip_block_refusal::alignment_invalid);
    GLINTFX_CHECK(b.buffer == 0);
    GLINTFX_CHECK(driver.created == 1);
    GLINTFX_CHECK(driver.deleted == 1);
}

// --- Destroy: deletes the buffer once and empties the binding; a second destroy is harmless. ---

void destroy_deletes_the_buffer_once() {
    reset_driver();
    gl_function_table gl = fake_table();
    clip_block_binding b = bind_clip_block(gl, k_program);
    destroy_clip_block_binding(gl, b);
    GLINTFX_CHECK(b.buffer == 0);
    GLINTFX_CHECK(driver.deleted == 1);
    destroy_clip_block_binding(gl, b);
    GLINTFX_CHECK(driver.deleted == 1);
}

} // namespace

GLINTFX_TEST(clip_block_binding_offset_rounding) { offset_rounds_up_to_any_positive_alignment(); }
GLINTFX_TEST(clip_block_binding_binds_block) { binds_the_block_and_makes_one_buffer(); }
GLINTFX_TEST(clip_block_binding_refuses_missing_block) { refuses_a_program_without_the_block(); }
GLINTFX_TEST(clip_block_binding_refuses_zero_alignment) {
    refuses_a_zero_alignment_and_deletes_its_buffer();
}
GLINTFX_TEST(clip_block_binding_destroy_once) { destroy_deletes_the_buffer_once(); }
