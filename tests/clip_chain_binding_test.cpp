// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>
#include <vector>

#include "draw2d/clip_chain_binding.hpp"
#include "draw2d/clip_shape_buffer.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_chain_binding_test.cpp - R2D-CLIP-SHAPE, slice F3b5: the binding of the clip block run by
// run, through a table of fake GL functions that record every call. The expected calls are written
// from the rule of the plan and the decision of 26/12 (a chain in sequence binds once), never from
// the code.

namespace {

using glintfx::draw2d::bind_clip_chain;
using glintfx::draw2d::clip_block;
using glintfx::draw2d::clip_chain_cursor;
using glintfx::draw2d::release_clip_chain;
using glintfx::render::gl_function_table;
using glintfx::render::GLenum;
using glintfx::render::GLintptr;
using glintfx::render::GLsizeiptr;
using glintfx::render::GLuint;

constexpr GLenum k_gl_uniform_buffer = 0x8A11; // GL_UNIFORM_BUFFER
constexpr GLuint k_point_zero = 0;
constexpr GLuint k_buffer = 41;

struct call {
    bool ranged = false; // glBindBufferRange, else glBindBufferBase
    GLuint buffer = 0;
    GLintptr offset = 0;
    GLsizeiptr size = 0;
};

std::vector<call> calls;

void GLINTFX_GL_APIENTRY fake_bind_range(GLenum target, GLuint index, GLuint buffer,
                                         GLintptr offset, GLsizeiptr size) {
    (void)target;
    (void)index;
    calls.push_back(call{true, buffer, offset, size});
}

void GLINTFX_GL_APIENTRY fake_bind_base(GLenum target, GLuint index, GLuint buffer) {
    (void)target;
    (void)index;
    calls.push_back(call{false, buffer, 0, 0});
}

gl_function_table fake_table() {
    gl_function_table table;
    table.glBindBufferRange = &fake_bind_range;
    table.glBindBufferBase = &fake_bind_base;
    return table;
}

// --- A chain in sequence binds once: offsets 0, 0, 256, 256, 0 make exactly three bindings, each
// of
//     sizeof(clip_block) bytes at the offset of its change. ---

void same_chain_in_sequence_binds_once() {
    calls.clear();
    gl_function_table gl = fake_table();
    clip_chain_cursor cursor;
    GLINTFX_CHECK(bind_clip_chain(gl, cursor, k_buffer, 0));
    GLINTFX_CHECK(!bind_clip_chain(gl, cursor, k_buffer, 0));
    GLINTFX_CHECK(bind_clip_chain(gl, cursor, k_buffer, 256));
    GLINTFX_CHECK(!bind_clip_chain(gl, cursor, k_buffer, 256));
    GLINTFX_CHECK(bind_clip_chain(gl, cursor, k_buffer, 0));
    GLINTFX_CHECK(calls.size() == 3);
    GLINTFX_CHECK(calls[0].ranged && calls[0].buffer == k_buffer && calls[0].offset == 0);
    GLINTFX_CHECK(calls[1].ranged && calls[1].offset == 256);
    GLINTFX_CHECK(calls[2].ranged && calls[2].offset == 0);
    GLINTFX_CHECK(calls[0].size == static_cast<GLsizeiptr>(sizeof(clip_block)));
    GLINTFX_CHECK(sizeof(clip_block) == 4112);
}

// --- Release leaves point 0 with no buffer (glBindBufferBase to 0), and the next bind calls GL
// again
//     even at the offset it had. ---

void release_empties_point_zero_and_forgets_the_offset() {
    calls.clear();
    gl_function_table gl = fake_table();
    clip_chain_cursor cursor;
    GLINTFX_CHECK(bind_clip_chain(gl, cursor, k_buffer, 256));
    release_clip_chain(gl, cursor);
    GLINTFX_CHECK(calls.size() == 2);
    GLINTFX_CHECK(!calls[1].ranged && calls[1].buffer == k_point_zero);
    GLINTFX_CHECK(!cursor.bound);
    GLINTFX_CHECK(bind_clip_chain(gl, cursor, k_buffer, 256));
    GLINTFX_CHECK(calls.size() == 3);
}

} // namespace

GLINTFX_TEST(clip_chain_binding_same_chain_binds_once) { same_chain_in_sequence_binds_once(); }
GLINTFX_TEST(clip_chain_binding_release_empties_point_zero) {
    release_empties_point_zero_and_forgets_the_offset();
}
