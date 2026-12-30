// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <map>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <cmath>
#include <limits>
#include <print>
#include <vector>

#include <glintfx/core/color.hpp>
#include <glintfx/core/ellipse.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/sink.hpp>
#include <glintfx/core/polygon.hpp>
#include <glintfx/core/segment.hpp>
#include <glintfx/draw2d/fill_rule.hpp>
#include <glintfx/draw2d/nine_patch.hpp>
#include <glintfx/draw2d/stroke.hpp>

#include "draw2d/renderer_2d_impl.hpp"
#include "draw2d/texture_2d_impl.hpp"
#include "draw2d/texture_release.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// renderer_2d_impl_test.cpp - R2D-BATCH, fatia B4. Proves the frame machine behind the public
// handle (renderer_2d_impl.hpp): what begin_frame/fill_*/flush/finish_frame do, in what order, and
// what the report and the error say - against a FAKE host and a table of FAKE GL functions that
// keep the bytes sent to the vertex buffer, so the paint order and the transform can be read back.
//
// A DECLARED DOWNGRADE (GODS_LAWS.md GL-09): no window, no driver. The real open() (which builds
// the host from a gltfx_gl_context) and what a real card does with the frame are the live cell of
// the parity test (B5). The literal GL enumerators are the registry's, never the constants of the
// code.

// S2b-fix2 (F-1 of the N1 re-review): the destructor is private, so only
// renderer_2d_impl::destroy() deletes the interior; destroy() makes the context current and deletes
// the GL objects first.
static_assert(!std::is_destructible_v<glintfx::renderer_2d_impl>,
              "renderer_2d_impl is deleted only by renderer_2d_impl::destroy()");

using glintfx::gltfx_err_code;
using glintfx::gltfx_frame_2d_desc;
using glintfx::gltfx_rgba;
using glintfx::renderer_2d_host;
using glintfx::renderer_2d_impl;
using glintfx::renderer_2d_options;
using glintfx::render::gl_function_table;
using glintfx::render::GLbitfield;
using glintfx::render::GLboolean;
using glintfx::render::GLchar;
using glintfx::render::GLenum;
using glintfx::render::GLfloat;
using glintfx::render::GLint;
using glintfx::render::GLintptr;
using glintfx::render::GLsizei;
using glintfx::render::GLsizeiptr;
using glintfx::render::GLuint;

namespace {

constexpr GLenum k_array_buffer = 0x8892;
constexpr GLenum k_element_array_buffer = 0x8893;
constexpr GLenum k_out_of_memory = 0x0505;
constexpr GLenum k_invalid_operation = 0x0502;
constexpr GLint k_viewport_location = 11;
constexpr GLint k_encode_location = 12;
constexpr GLint k_textured_location = 13;        // T4b-B1: u_textured
constexpr GLint k_texture_location = 14;         // T4b-B1: u_texture
constexpr GLint k_stencil_discard_location = 15; // R2D-SPRITE-SHADE H3b: u_stencil_discard
constexpr GLenum k_stencil_test = 0x0B90;
constexpr GLbitfield k_stencil_buffer_bit = 0x00000400;
constexpr GLbitfield k_color_buffer_bit = 0x00004000;

struct fake_card {
    GLuint next_id = 1;
    GLuint bound_array_buffer = 0;
    std::vector<GLenum> error_queue;
    GLenum error_from_draw = 0;
    bool fail_compile = false;
    int objects_created = 0;
    int objects_deleted = 0;
    GLuint bound_uniform_buffer = 0; // R2D-CLIP-SHAPE F3: the GL_UNIFORM_BUFFER binding
    GLuint uniform_buffer = 0;       // the id the last GL_UNIFORM_BUFFER upload went to
    int uniform_uploads = 0;         // glBufferData on GL_UNIFORM_BUFFER
    int uniform_buffers_deleted = 0; // glDeleteBuffers of uniform_buffer
    // R2D-CLIP-SHAPE F4-1: the card refuses the shape data sent to GL_UNIFORM_BUFFER (its own
    // out-of-memory, queued after the send, as a driver reports it).
    bool refuse_uniform_upload = false;
    int uniform_range_binds = 0;    // glBindBufferRange of point 0 on GL_UNIFORM_BUFFER
    int uniform_base_binds = 0;     // glBindBufferBase of point 0 on GL_UNIFORM_BUFFER
    int clip_block_bindings = 0;    // glUniformBlockBinding to binding point 0
    std::vector<std::string> calls; // "clear", "upload", "draw", "use_program" in order
    std::array<float, 4> clear_color{};
    std::vector<unsigned char> vertex_bytes; // the last sub-data sent to the array buffer
    // N5b-1 fixture: every sub-data sent to an array buffer, keyed by the buffer bound when it was
    // sent, so the common and the frame buffer keep their own records (vertex_bytes stays as it
    // was).
    std::map<GLuint, std::vector<unsigned char>> sent_by_buffer;
    std::vector<unsigned char> index_bytes; // the last sub-data sent to the element-array buffer
    std::vector<int> draw_counts;
    std::vector<GLuint> draw_buffers; // the buffer last uploaded before each draw, in draw order
    GLuint last_uploaded_buffer = 0;
    std::pair<float, float> viewport_uniform{-1.0F, -1.0F};
    GLuint viewport_program = 0; // the program that was current when the viewport was sent
    int encode_uniform = -1;
    int gl_calls = 0;
    GLuint current_program = 0;
    GLuint current_vao = 0;
    GLuint program_at_draw = 0;
    std::array<int, 65536> cap_state{}; // 0 unknown, 1 enabled, 2 disabled, by enumerator
    // R2D-CLIP-RECT C3a: every scissor call and every draw, in order. 'S' glScissor (the box),
    // 'E' and 'D' the test on and off, 'W' a draw with the test and the box as they were. Apart
    // from `calls`, so the existing sequences are not disturbed.
    struct scissor_entry {
        char kind = 0;
        bool on = false;
        GLint x = 0;
        GLint y = 0;
        GLsizei w = 0;
        GLsizei h = 0;
    };
    std::vector<scissor_entry> scissor_log;
    bool scissor_on = false;
    GLint box_x = 0;
    GLint box_y = 0;
    GLsizei box_w = 0;
    GLsizei box_h = 0;
    std::array<GLint, 4> viewport{-1, -1, -1, -1};
    // T4b-B1: the texture bound to unit 0, the program's u_textured and u_texture as last set, and
    // what each draw call saw of the two.
    GLuint bound_texture = 0;
    int textured_uniform = -1;
    int texture_unit_uniform = -1;
    std::vector<GLuint> texture_at_draw;
    std::vector<int> textured_at_draw;
    // R2D-SPRITE-SHADE H3b: u_stencil_discard as last set, the color mask (its red channel), the
    // stencil clears, and what each draw call saw of the three and of the stencil test.
    int stencil_discard_uniform = -1;
    bool color_on = true;
    int stencil_clears = 0;
    std::vector<int> stencil_discard_at_draw;
    // R2D-SPRITE-SHADE H3b-2: the mask of every glClear, in order (R2D-CLEAR-MASK-TEST), and what
    // the surface answers when create() asks for its stencil bits (D-W8-1328).
    std::vector<GLbitfield> clear_masks;
    GLint surface_stencil_type = 0x8218; // GL_FRAMEBUFFER_DEFAULT
    GLint surface_stencil_size = 8;
    std::vector<bool> stencil_test_at_draw;
    std::vector<bool> color_at_draw;
};
fake_card card;

struct fake_context {
    bool fail_current = false;
    int current_calls = 0;
    std::uint32_t width = 800;
    std::uint32_t height = 600;
    int calls_seen_at_failure = -1;
};
fake_context context;

void reset() {
    card = fake_card{};
    context = fake_context{};
}

glintfx::gltfx_rslt<void> fake_make_current(void *) noexcept {
    ++context.current_calls;
    if (context.fail_current) {
        context.calls_seen_at_failure = card.gl_calls;
        return glintfx::gltfx_rslt<void>::err(
            glintfx::gltfx_err(gltfx_err_code::platform_failure).with_rejected_value("context"));
    }
    return glintfx::gltfx_rslt<void>::ok();
}
std::pair<std::uint32_t, std::uint32_t> fake_surface_size(const void *) noexcept {
    return {context.width, context.height};
}
renderer_2d_host fake_host() {
    return renderer_2d_host{&context, &fake_make_current, &fake_surface_size};
}

// Every table function counts itself; only those the frame machine reads back do more.
#define GLINTFX_COUNT() ++card.gl_calls
GLuint GLINTFX_GL_APIENTRY f_create(GLenum) {
    GLINTFX_COUNT();
    ++card.objects_created;
    return card.next_id++;
}
GLuint GLINTFX_GL_APIENTRY f_create_program() {
    GLINTFX_COUNT();
    ++card.objects_created;
    return card.next_id++;
}
void GLINTFX_GL_APIENTRY f_shader_source(GLuint, GLsizei, const GLchar *const *, const GLint *) {
    GLINTFX_COUNT();
}
void GLINTFX_GL_APIENTRY f_one(GLuint) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_delete(GLuint) {
    GLINTFX_COUNT();
    ++card.objects_deleted;
}
void GLINTFX_GL_APIENTRY f_attach(GLuint, GLuint) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_shaderiv(GLuint, GLenum pname, GLint *params) {
    GLINTFX_COUNT();
    *params = pname == 0x8B81 ? (card.fail_compile ? 0 : 1) : 1;
}
void GLINTFX_GL_APIENTRY f_get_log(GLuint, GLsizei, GLsizei *length, GLchar *) {
    GLINTFX_COUNT();
    *length = 0;
}
void GLINTFX_GL_APIENTRY f_programiv(GLuint, GLenum, GLint *params) {
    GLINTFX_COUNT();
    *params = 1;
}
GLint GLINTFX_GL_APIENTRY f_uniform_location(GLuint, const GLchar *name) {
    GLINTFX_COUNT();
    if (std::strcmp(name, "u_textured") == 0) {
        return k_textured_location;
    }
    if (std::strcmp(name, "u_texture") == 0) {
        return k_texture_location;
    }
    if (std::strcmp(name, "u_stencil_discard") == 0) {
        return k_stencil_discard_location;
    }
    return std::strcmp(name, "u_encode_srgb") == 0 ? k_encode_location : k_viewport_location;
}
void GLINTFX_GL_APIENTRY f_gen(GLsizei n, GLuint *ids) {
    GLINTFX_COUNT();
    for (GLsizei i = 0; i < n; ++i) {
        ids[i] = card.next_id++;
        ++card.objects_created;
    }
}
void GLINTFX_GL_APIENTRY f_delete_many(GLsizei n, const GLuint *ids) {
    GLINTFX_COUNT();
    card.objects_deleted += n;
    for (GLsizei i = 0; i < n; ++i) {
        if (card.uniform_buffer != 0 && ids[i] == card.uniform_buffer) {
            ++card.uniform_buffers_deleted;
        }
    }
}
// GL_UNIFORM_BUFFER, as the GL 3.3 specification names it (R2D-CLIP-SHAPE F3).
constexpr GLenum k_uniform_buffer = 0x8A11;
void GLINTFX_GL_APIENTRY f_bind_buffer(GLenum target, GLuint id) {
    GLINTFX_COUNT();
    if (target == k_array_buffer) {
        card.bound_array_buffer = id;
    }
    if (target == k_uniform_buffer) {
        card.bound_uniform_buffer = id;
    }
}
GLuint GLINTFX_GL_APIENTRY f_uniform_block_index(GLuint, const GLchar *) {
    GLINTFX_COUNT();
    return 0; // every program of the fake has its clip block at index 0
}
void GLINTFX_GL_APIENTRY f_uniform_block_binding(GLuint, GLuint, GLuint binding) {
    GLINTFX_COUNT();
    if (binding == 0) {
        ++card.clip_block_bindings;
    }
}
// R2D-CLIP-SHAPE F4-1: a run of shaped pieces binds its chain with glBindBufferRange, and the end
// of a shaped frame releases point 0 with glBindBufferBase. Both are counted, not simulated.
void GLINTFX_GL_APIENTRY f_bind_buffer_range(GLenum target, GLuint binding_point, GLuint, GLintptr,
                                             GLsizeiptr) {
    GLINTFX_COUNT();
    if (target == k_uniform_buffer && binding_point == 0) {
        ++card.uniform_range_binds;
    }
}
void GLINTFX_GL_APIENTRY f_bind_buffer_base(GLenum target, GLuint binding_point, GLuint) {
    GLINTFX_COUNT();
    if (target == k_uniform_buffer && binding_point == 0) {
        ++card.uniform_base_binds;
    }
}
void GLINTFX_GL_APIENTRY f_bind_array(GLuint id) {
    GLINTFX_COUNT();
    card.current_vao = id;
}
void GLINTFX_GL_APIENTRY f_use_program(GLuint id) {
    GLINTFX_COUNT();
    card.current_program = id;
}
void GLINTFX_GL_APIENTRY f_buffer_data(GLenum target, GLsizeiptr, const void *, GLenum) {
    GLINTFX_COUNT();
    if (target == k_uniform_buffer) {
        ++card.uniform_uploads;
        card.uniform_buffer = card.bound_uniform_buffer;
    }
}
void GLINTFX_GL_APIENTRY f_sub_data(GLenum target, GLintptr, GLsizeiptr size, const void *data) {
    GLINTFX_COUNT();
    if (target == k_uniform_buffer && card.refuse_uniform_upload) {
        card.error_queue.push_back(k_out_of_memory);
    }
    if (target == k_array_buffer) {
        card.calls.emplace_back("upload");
        card.vertex_bytes.assign(static_cast<const unsigned char *>(data),
                                 static_cast<const unsigned char *>(data) + size);
        card.last_uploaded_buffer = card.bound_array_buffer;
        card.sent_by_buffer[card.bound_array_buffer].assign(
            static_cast<const unsigned char *>(data),
            static_cast<const unsigned char *>(data) + size);
    }
    if (target == k_element_array_buffer) {
        card.index_bytes.assign(static_cast<const unsigned char *>(data),
                                static_cast<const unsigned char *>(data) + size);
    }
}
void GLINTFX_GL_APIENTRY f_enable_attrib(GLuint) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_attrib_pointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *) {
    GLINTFX_COUNT();
}
void GLINTFX_GL_APIENTRY f_draw(GLenum, GLsizei count, GLenum, const void *) {
    GLINTFX_COUNT();
    card.calls.emplace_back("draw");
    card.program_at_draw = card.current_program;
    card.draw_counts.push_back(count);
    card.draw_buffers.push_back(card.last_uploaded_buffer);
    card.texture_at_draw.push_back(card.bound_texture);
    card.textured_at_draw.push_back(card.textured_uniform);
    card.stencil_discard_at_draw.push_back(card.stencil_discard_uniform);
    card.stencil_test_at_draw.push_back(card.cap_state.at(k_stencil_test) == 1);
    card.color_at_draw.push_back(card.color_on);
    card.scissor_log.push_back(
        {'W', card.scissor_on, card.box_x, card.box_y, card.box_w, card.box_h});
    if (card.error_from_draw != 0) {
        card.error_queue.push_back(card.error_from_draw);
    }
}
GLenum GLINTFX_GL_APIENTRY f_get_error() {
    GLINTFX_COUNT();
    if (card.error_queue.empty()) {
        return 0;
    }
    const GLenum first = card.error_queue.front();
    card.error_queue.erase(card.error_queue.begin());
    return first;
}
void GLINTFX_GL_APIENTRY f_clear_color(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    GLINTFX_COUNT();
    card.clear_color = {r, g, b, a};
}
void GLINTFX_GL_APIENTRY f_clear(GLbitfield mask) {
    GLINTFX_COUNT();
    card.calls.emplace_back("clear");
    card.clear_masks.push_back(mask);
    if ((mask & k_stencil_buffer_bit) != 0) {
        ++card.stencil_clears;
    }
    if ((mask & k_color_buffer_bit) != 0) {
        // R2D-CLIP-RECT C3a: a colour clear is logged with the test as it was at that call.
        card.scissor_log.push_back({'C', card.scissor_on, 0, 0, 0, 0});
    }
}
void GLINTFX_GL_APIENTRY f_uniform2f(GLint location, GLfloat x, GLfloat y) {
    GLINTFX_COUNT();
    if (location == k_viewport_location) {
        card.viewport_uniform = {x, y};
        card.viewport_program = card.current_program;
    }
}
void GLINTFX_GL_APIENTRY f_uniform1i(GLint location, GLint value) {
    GLINTFX_COUNT();
    if (location == k_encode_location) {
        card.encode_uniform = value;
    }
    if (location == k_textured_location) {
        card.textured_uniform = value;
    }
    if (location == k_texture_location) {
        card.texture_unit_uniform = value;
    }
    if (location == k_stencil_discard_location) {
        card.stencil_discard_uniform = value;
    }
}
void GLINTFX_GL_APIENTRY f_bind_texture(GLenum, GLuint texture) {
    GLINTFX_COUNT();
    card.bound_texture = texture;
}
void GLINTFX_GL_APIENTRY f_enum(GLenum) { GLINTFX_COUNT(); }
// GL_SCISSOR_TEST, as the vendored registry names it (R2D-CLIP-RECT C3a).
constexpr GLenum k_scissor_test = 0x0C11;
void GLINTFX_GL_APIENTRY f_enable(GLenum cap) {
    GLINTFX_COUNT();
    card.cap_state.at(cap) = 1;
    if (cap == k_scissor_test) {
        card.scissor_on = true;
        card.scissor_log.push_back({'E', true, 0, 0, 0, 0});
    }
}
void GLINTFX_GL_APIENTRY f_disable(GLenum cap) {
    GLINTFX_COUNT();
    card.cap_state.at(cap) = 2;
    if (cap == k_scissor_test) {
        card.scissor_on = false;
        card.scissor_log.push_back({'D', false, 0, 0, 0, 0});
    }
}
void GLINTFX_GL_APIENTRY f_scissor(GLint x, GLint y, GLsizei w, GLsizei h) {
    GLINTFX_COUNT();
    card.box_x = x;
    card.box_y = y;
    card.box_w = w;
    card.box_h = h;
    card.scissor_log.push_back({'S', card.scissor_on, x, y, w, h});
}
void GLINTFX_GL_APIENTRY f_enum_uint(GLenum, GLuint) { GLINTFX_COUNT(); }
// R2D-SPRITE-SHADE H3b-2: create() asks the surface for its stencil bits (surface_stencil.hpp,
// whose own test proves the reading); no framebuffer of the consumer is bound on this card.
// GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT (R2D-CLIP-SHAPE F3): a positive alignment, as a driver gives.
constexpr GLenum k_uniform_buffer_offset_alignment = 0x8A34;
void GLINTFX_GL_APIENTRY f_get_integerv(GLenum pname, GLint *out) {
    GLINTFX_COUNT();
    *out = pname == k_uniform_buffer_offset_alignment ? 256 : 0;
}
void GLINTFX_GL_APIENTRY f_attachment(GLenum, GLenum, GLenum pname, GLint *out) {
    GLINTFX_COUNT();
    *out = pname == 0x8CD0 ? card.surface_stencil_type : card.surface_stencil_size;
}
void GLINTFX_GL_APIENTRY f_enum_enum(GLenum, GLenum) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_blend4(GLenum, GLenum, GLenum, GLenum) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_color_mask(GLboolean red, GLboolean, GLboolean, GLboolean) {
    GLINTFX_COUNT();
    card.color_on = red != 0;
}
void GLINTFX_GL_APIENTRY f_pixel_store(GLenum, GLint) { GLINTFX_COUNT(); }
// R2D-SPRITE-SHADE H3a: every flush leaves the stencil at the GL defaults (gl_state_contract.hpp).
void GLINTFX_GL_APIENTRY f_stencil_func(GLenum, GLint, GLuint) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_stencil_op(GLenum, GLenum, GLenum) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_stencil_mask(GLuint) { GLINTFX_COUNT(); }
// R2D-SPRITE-SHADE H3b: the first shadow of a segment clears the stencil.
void GLINTFX_GL_APIENTRY f_clear_stencil(GLint) { GLINTFX_COUNT(); }
void GLINTFX_GL_APIENTRY f_viewport(GLint x, GLint y, GLsizei w, GLsizei h) {
    GLINTFX_COUNT();
    card.viewport = {x, y, w, h};
}

gl_function_table fake_table() {
    gl_function_table t;
    t.glCreateShader = &f_create;
    t.glCreateProgram = &f_create_program;
    t.glShaderSource = &f_shader_source;
    t.glCompileShader = &f_one;
    t.glGetShaderiv = &f_shaderiv;
    t.glGetShaderInfoLog = &f_get_log;
    t.glDeleteShader = &f_delete;
    t.glAttachShader = &f_attach;
    t.glDetachShader = &f_attach;
    t.glLinkProgram = &f_one;
    t.glGetProgramiv = &f_programiv;
    t.glGetProgramInfoLog = &f_get_log;
    t.glDeleteProgram = &f_delete;
    t.glGetUniformLocation = &f_uniform_location;
    t.glGenVertexArrays = &f_gen;
    t.glGenBuffers = &f_gen;
    t.glDeleteVertexArrays = &f_delete_many;
    t.glDeleteBuffers = &f_delete_many;
    t.glBindVertexArray = &f_bind_array;
    t.glBindBuffer = &f_bind_buffer;
    t.glBufferData = &f_buffer_data;
    t.glBufferSubData = &f_sub_data;
    t.glEnableVertexAttribArray = &f_enable_attrib;
    t.glVertexAttribPointer = &f_attrib_pointer;
    t.glDrawElements = &f_draw;
    t.glGetError = &f_get_error;
    t.glClearColor = &f_clear_color;
    t.glClear = &f_clear;
    t.glScissor = &f_scissor;
    t.glUniform2f = &f_uniform2f;
    t.glUniform1i = &f_uniform1i;
    t.glUseProgram = &f_use_program;
    t.glActiveTexture = &f_enum;
    t.glBindFramebuffer = &f_enum_uint;
    t.glBindTexture = &f_bind_texture;
    t.glBlendEquationSeparate = &f_enum_enum;
    t.glBlendFuncSeparate = &f_blend4;
    t.glColorMask = &f_color_mask;
    t.glDisable = &f_disable;
    t.glEnable = &f_enable;
    t.glPixelStorei = &f_pixel_store;
    t.glPolygonMode = &f_enum_enum;
    t.glViewport = &f_viewport;
    t.glStencilFunc = &f_stencil_func;
    t.glStencilOp = &f_stencil_op;
    t.glStencilMask = &f_stencil_mask;
    t.glClearStencil = &f_clear_stencil;
    t.glGetIntegerv = &f_get_integerv;
    t.glGetFramebufferAttachmentParameteriv = &f_attachment;
    t.glGetUniformBlockIndex = &f_uniform_block_index;
    t.glUniformBlockBinding = &f_uniform_block_binding;
    t.glBindBufferRange = &f_bind_buffer_range;
    t.glBindBufferBase = &f_bind_buffer_base;
    return t;
}

// The renderer keeps its own copy of the table, so the local one may go away after create().
renderer_2d_impl *make(bool srgb, std::size_t reserve = 16) {
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(fake_host(), table, renderer_2d_options{srgb, reserve});
    GLINTFX_CHECK(created.has_value());
    return created.has_value() ? created.value() : nullptr;
}

// A check must FAIL, never crash, when nothing was drawn: the first draw count, or -1.
int first_draw_count() { return card.draw_counts.empty() ? -1 : card.draw_counts.front(); }
std::string first_call() { return card.calls.empty() ? std::string() : card.calls.front(); }

// The public rule of the report: every submitted piece ends in exactly one of four places.
bool ends_add_up(const glintfx::gltfx_frame_2d_report &r) {
    return r.pieces_submitted == r.pieces_drawn + r.pieces_refused +
                                     r.pieces_dropped_out_of_memory +
                                     r.pieces_dropped_graphics_failure;
}

glintfx::gltfx_rect_world rect(double x, double y, double w, double h) {
    return glintfx::gltfx_rect_world{{x, y}, {w, h}};
}

constexpr gltfx_rgba k_red{1.0F, 0.0F, 0.0F, 1.0F};
constexpr gltfx_rgba k_blue{0.0F, 0.0F, 1.0F, 1.0F};
constexpr glintfx::gltfx_draw_layer k_layer_0{0};

// The floats of one vertex sent to the card: {x, y, u, v, r, g, b, a, q} (T4a, D-W8-406).
constexpr std::size_t k_floats_per_vertex = 9;

// The first vertex of the k-th piece drawn: {x, y, u, v, r, g, b, a, q} as floats, 4 vertices a
// piece.
float sent(std::size_t piece, std::size_t field) {
    float value = -12345.0F;
    const std::size_t at = (piece * 4 * k_floats_per_vertex + field) * sizeof(float);
    if (at + sizeof(float) <= card.vertex_bytes.size()) {
        std::memcpy(&value, card.vertex_bytes.data() + at, sizeof(float));
    }
    return value;
}

bool deny_growth = false;
void *denying_reallocate(void *block, std::size_t bytes) noexcept {
    return deny_growth ? nullptr : std::realloc(block, bytes);
}
void plain_release(void *block) noexcept { std::free(block); }

// Counts every growth the renderer asks for (S2b-fix1, M9): a call that must store nothing is
// proved by this count staying where it was.
std::size_t reallocations = 0;
void *counting_reallocate(void *block, std::size_t bytes) noexcept {
    ++reallocations;
    return std::realloc(block, bytes);
}

// The k-th vertex sent, field f of {x, y, u, v, r, g, b, a, q}: a triangle piece has no fixed four.
float sent_vertex(std::size_t vertex, std::size_t field) {
    return sent(0, (vertex * k_floats_per_vertex) + field);
}

// The k-th index sent to the element-array buffer, or 0xFFFFFFFF when fewer were sent.
std::uint32_t sent_index(std::size_t k) {
    std::uint32_t value = 0xFFFFFFFFU;
    const std::size_t at = k * sizeof(std::uint32_t);
    if (at + sizeof(std::uint32_t) <= card.index_bytes.size()) {
        std::memcpy(&value, card.index_bytes.data() + at, sizeof(std::uint32_t));
    }
    return value;
}

// The indices sent to the element-array buffer, in order.
std::vector<std::uint32_t> sent_indices() {
    std::vector<std::uint32_t> indices(card.index_bytes.size() / sizeof(std::uint32_t));
    for (std::size_t k = 0; k < indices.size(); ++k) {
        indices[k] = sent_index(k);
    }
    return indices;
}

glintfx::gltfx_vertex_2d_world corner_at(double x, double y) {
    return glintfx::gltfx_vertex_2d_world{{x, y}, k_red};
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_one_rect_is_one_draw_call_and_one_piece_in_the_report) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(10, 20, 30, 40), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().draw_calls, std::uint64_t{1});
    GLINTFX_CHECK_EQ(card.draw_counts.size(), std::size_t{1});
    GLINTFX_CHECK_EQ(first_draw_count(), 6);
    GLINTFX_CHECK_EQ(sent(0, 0), 10.0F); // top-left x
    GLINTFX_CHECK_EQ(sent(0, 1), 20.0F); // top-left y
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_paint_order_is_layer_then_submission) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, glintfx::gltfx_draw_layer{5});
    renderer->fill_rect(rect(0, 0, 1, 1), k_blue, glintfx::gltfx_draw_layer{1});
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(sent(0, 6), 1.0F); // the first piece painted is blue: its b
    GLINTFX_CHECK_EQ(sent(0, 4), 0.0F);
    GLINTFX_CHECK_EQ(sent(1, 4), 1.0F); // the second is red
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_order_never_crosses_a_flush) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, glintfx::gltfx_draw_layer{5});
    renderer->flush();
    renderer->fill_rect(rect(0, 0, 1, 1), k_blue, glintfx::gltfx_draw_layer{1});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().flushes, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().draw_calls, std::uint64_t{2});
    GLINTFX_CHECK_EQ(sent(0, 6), 1.0F); // the LAST upload (after the flush) is the blue piece
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_transform_is_applied_when_the_piece_is_submitted) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 100.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 2.0, .y = 2.0},
    });
    renderer->fill_rect(rect(1, 1, 1, 1), k_red, k_layer_0);
    renderer->begin_batch(); // changing batch afterwards moves nothing already submitted
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().batches,
                     std::uint64_t{3}); // the pixel-direct one and the two begun
    GLINTFX_CHECK_EQ(sent(0, 0), 102.0F);
    GLINTFX_CHECK_EQ(sent(0, 1), 2.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_every_frame_starts_in_the_pixel_direct_batch) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 100.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 1.0, .y = 1.0},
    });
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(1, 1, 1, 1), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(sent(0, 0), 1.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_refused_piece_is_counted_and_the_frame_is_still_ok) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(std::numeric_limits<double>::quiet_NaN(), 0, 1, 1), k_red, k_layer_0);
    renderer->fill_rect(rect(0, 0, -1, 1), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{2});
    GLINTFX_CHECK(report.value().first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number);
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_quad_is_two_triangles_like_a_rect) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_quad(glintfx::gltfx_quad_world{{0, 0}, {4, 1}, {5, 5}, {0, 4}}, k_red,
                        k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(first_draw_count(), 6);
    GLINTFX_CHECK_EQ(sent_vertex(1, 0),
                     4.0F); // vertex 1 x: the top-right corner, in the order given
    GLINTFX_CHECK_EQ(sent_vertex(1, 1), 1.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_finish_frame_with_no_frame_open_is_invalid_argument_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::invalid_argument);
        GLINTFX_CHECK_EQ(std::string(report.err().rejected_value()), std::string("frame"));
    }
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_piece_with_no_frame_open_is_counted_outside_the_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_dropped_outside_frame, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_frame_begun_over_an_open_one_abandons_it_undrawn) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().frames_abandoned, std::uint64_t{1});
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_clear_color_is_written_as_is_with_the_surface_encoding) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{gltfx_rgba{0.25F, 0.5F, 0.75F, 1.0F}});
    GLINTFX_CHECK_EQ(card.clear_color[0], 0.25F);
    GLINTFX_CHECK_EQ(card.clear_color[1], 0.5F);
    GLINTFX_CHECK_EQ(card.clear_color[2], 0.75F);
    GLINTFX_CHECK_EQ(first_call(), std::string("clear"));
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_clear_color_is_encoded_on_the_cpu_without_the_surface_encoding) {
    reset();
    renderer_2d_impl *renderer = make(false);
    renderer->begin_frame(gltfx_frame_2d_desc{gltfx_rgba{0.5F, 0.0F, 1.0F, 0.5F}});
    // sRGB of linear 0.5 is 0.735357...; 0 and 1 stay; the alpha is never encoded.
    GLINTFX_CHECK(std::fabs(card.clear_color[0] - 0.735357F) < 1.0e-4F);
    GLINTFX_CHECK_EQ(card.clear_color[1], 0.0F);
    GLINTFX_CHECK(std::fabs(card.clear_color[2] - 1.0F) < 1.0e-6F);
    GLINTFX_CHECK_EQ(card.clear_color[3], 0.5F);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_no_clear_color_means_no_clear) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(first_draw_count(), 6); // the frame WAS drawn, only not cleared
    for (const std::string &call : card.calls) {
        GLINTFX_CHECK(call != "clear");
    }
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_program_gets_the_surface_size_and_the_encoding_switch) {
    reset();
    renderer_2d_impl *renderer = make(false);
    context.width = 1280;
    context.height = 720;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(card.viewport_uniform.first, 1280.0F);
    GLINTFX_CHECK_EQ(card.viewport_uniform.second, 720.0F);
    GLINTFX_CHECK_EQ(card.encode_uniform, 1); // the option is OFF: the shader encodes
    renderer_2d_impl::destroy(renderer);

    reset();
    renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(card.encode_uniform, 0);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_card_out_of_memory_in_the_draw_is_out_of_memory_with_the_token) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    card.error_from_draw = k_out_of_memory;
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
        GLINTFX_CHECK_EQ(std::string(report.err().rejected_value()), std::string("draw"));
    }
    // "When there is an error, the report is still there": the piece was accepted and did NOT reach
    // the card, so it is not counted as drawn (D-B4-1).
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_submitted, std::uint64_t{1});
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_dropped_graphics_failure,
                     std::uint64_t{1});
    GLINTFX_CHECK(ends_add_up(renderer->last_frame_report()));
    renderer_2d_impl::destroy(renderer);
}

// The card's own OUT_OF_MEMORY counts in pieces_dropped_graphics_failure;
// pieces_dropped_out_of_memory is the memory of the library itself (errata sec. 19, addendum to
// D-B4-1).
GLINTFX_TEST(renderer_2d_impl_the_cards_out_of_memory_is_counted_as_a_graphics_failure) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    card.error_from_draw = k_out_of_memory;
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        // What the E4 promises: the error says out_of_memory, with the card's own code (0x0505).
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
        GLINTFX_CHECK_EQ(report.err().os_error_code(), std::int64_t{k_out_of_memory});
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_dropped_graphics_failure, std::uint64_t{1});
    GLINTFX_CHECK_EQ(last.pieces_dropped_out_of_memory, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_any_other_card_error_in_the_draw_is_platform_failure_with_its_code) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    card.error_from_draw = k_invalid_operation;
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::platform_failure);
        GLINTFX_CHECK_EQ(report.err().os_error_code(), std::int64_t{k_invalid_operation});
    }
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_context_that_cannot_be_made_current_is_the_error_of_finish_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    const int calls_before = card.gl_calls;
    context.fail_current = true;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::platform_failure);
        GLINTFX_CHECK_EQ(std::string(report.err().rejected_value()), std::string("context"));
    }
    // With no current context NO GL function is called: none of the frame touched the card.
    GLINTFX_CHECK_EQ(card.gl_calls, calls_before);
    GLINTFX_CHECK(card.draw_counts.empty());
    // The piece was accepted and never drawn: submitted, and no other end.
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_submitted, std::uint64_t{1});
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_dropped_graphics_failure,
                     std::uint64_t{1});
    GLINTFX_CHECK(ends_add_up(renderer->last_frame_report()));
    context.fail_current = false;
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_gl_objects_created_are_all_deleted_by_destroy) {
    reset();
    renderer_2d_impl *renderer = make(true);
    GLINTFX_CHECK(card.objects_created > 0);
    context.current_calls = 0;
    renderer_2d_impl::destroy(renderer);
    GLINTFX_CHECK_EQ(context.current_calls, 1); // the renderer's own context is made current first
    GLINTFX_CHECK_EQ(card.objects_deleted, card.objects_created);
}

GLINTFX_TEST(renderer_2d_impl_destroy_of_null_is_harmless) {
    reset();
    renderer_2d_impl::destroy(nullptr);
    GLINTFX_CHECK_EQ(context.current_calls, 0);
}

GLINTFX_TEST(renderer_2d_impl_a_failed_create_leaves_no_gl_object_alive) {
    reset();
    card.fail_compile = true;
    const gl_function_table table = fake_table();
    const auto created =
        renderer_2d_impl::create(fake_host(), table, renderer_2d_options{true, 16});
    GLINTFX_CHECK(created.has_error());
    GLINTFX_CHECK_EQ(card.objects_deleted, card.objects_created);
}

GLINTFX_TEST(renderer_2d_impl_more_pieces_than_reserved_are_all_drawn) {
    reset();
    renderer_2d_impl *renderer = make(true, 2);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    for (int i = 0; i < 100; ++i) {
        renderer->fill_rect(rect(i, 0, 1, 1), k_red, k_layer_0);
    }
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{100});
    GLINTFX_CHECK_EQ(first_draw_count(), 600);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_last_report_is_the_one_finish_frame_returned) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_drawn, report.value().pieces_drawn);
    GLINTFX_CHECK_EQ(renderer->last_frame_report().draw_calls, report.value().draw_calls);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_piece_dropped_for_lack_of_memory_is_counted_and_is_the_error) {
    reset();
    deny_growth = false;
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 1,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    deny_growth =
        true; // from here the storage cannot grow: what fits is drawn, the rest is counted
    for (int i = 0; i < 100; ++i) {
        renderer->fill_rect(rect(i, 0, 1, 1), k_red, k_layer_0);
    }
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_submitted, std::uint64_t{100});
    GLINTFX_CHECK(last.pieces_dropped_out_of_memory > 0);
    GLINTFX_CHECK(last.pieces_drawn > 0);
    GLINTFX_CHECK_EQ(last.pieces_drawn + last.pieces_dropped_out_of_memory, std::uint64_t{100});
    GLINTFX_CHECK(ends_add_up(last));
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_first_error_of_the_frame_is_the_one_returned) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    card.error_from_draw = k_invalid_operation;
    renderer->flush(); // the FIRST error: a card that refuses the draw
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    card.error_from_draw = k_out_of_memory;
    const auto report = renderer->finish_frame(); // the SECOND error
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::platform_failure);
        GLINTFX_CHECK_EQ(report.err().os_error_code(), std::int64_t{k_invalid_operation});
    }
    GLINTFX_CHECK(ends_add_up(renderer->last_frame_report()));
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_dropped_graphics_failure,
                     std::uint64_t{2});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_begin_batch_without_a_transform_goes_back_to_pixels_mid_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 100.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 1.0, .y = 1.0},
    });
    renderer->fill_rect(rect(1, 1, 1, 1), k_red, k_layer_0);
    renderer->begin_batch(); // pixel-direct again, in the MIDDLE of the frame
    renderer->fill_rect(rect(1, 1, 1, 1), k_blue, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(sent(0, 0), 101.0F);
    GLINTFX_CHECK_EQ(sent(1, 0), 1.0F);
    renderer_2d_impl::destroy(renderer);
}

// The closed list of the state left behind (B0-I5): after every flush() and at the end of a frame,
// even an empty one.
GLINTFX_TEST(
    renderer_2d_impl_the_gl_state_left_after_a_flush_and_after_the_frame_is_the_closed_list) {
    constexpr GLenum k_blend = 0x0BE2;
    constexpr GLenum k_depth_test = 0x0B71;
    constexpr GLenum k_framebuffer_srgb = 0x8DB9;
    reset();
    renderer_2d_impl *renderer = make(false);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->flush();
    GLINTFX_CHECK(card.program_at_draw != 0); // while drawing, the renderer's program is in use
    GLINTFX_CHECK_EQ(card.current_program, GLuint{0});
    GLINTFX_CHECK_EQ(card.current_vao, GLuint{0});
    GLINTFX_CHECK_EQ(card.bound_array_buffer, GLuint{0});
    GLINTFX_CHECK_EQ(card.cap_state.at(k_blend), 1);
    GLINTFX_CHECK_EQ(card.cap_state.at(k_depth_test), 2);
    GLINTFX_CHECK_EQ(card.cap_state.at(k_framebuffer_srgb), 2); // the option is off
    GLINTFX_CHECK_EQ(card.viewport[2], 800);
    GLINTFX_CHECK_EQ(card.viewport[3], 600);
    card.current_program = 99; // dirty it: the end of an EMPTY frame must leave it clean again
    card.current_vao = 99;
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(card.current_program, GLuint{0});
    GLINTFX_CHECK_EQ(card.current_vao, GLuint{0});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_error_of_the_card_comes_before_out_of_memory) {
    reset();
    deny_growth = false;
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 1,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    deny_growth = true;
    for (int i = 0; i < 100; ++i) {
        renderer->fill_rect(rect(i, 0, 1, 1), k_red, k_layer_0);
    }
    card.error_from_draw =
        k_invalid_operation; // a card error AND pieces dropped for lack of memory
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::platform_failure);
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK(last.pieces_dropped_out_of_memory > 0);
    GLINTFX_CHECK(last.pieces_dropped_graphics_failure > 0);
    GLINTFX_CHECK(ends_add_up(last));
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_default_reserve_holds_a_thousand_pieces_without_growing) {
    reset();
    deny_growth = false;
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 0, // 0 lets the renderer choose
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    deny_growth = true; // nothing may grow from here: the first frames "do not grow storage"
    for (int i = 0; i < 1024; ++i) {
        renderer->fill_rect(rect(i, 0, 1, 1), k_red, k_layer_0);
    }
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_drawn, std::uint64_t{1024});
    renderer_2d_impl::destroy(renderer);
}

// Two windows, two renderers: every method that touches GL makes ITS context current first.
GLINTFX_TEST(renderer_2d_impl_flush_makes_the_context_current_again) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const int after_begin = context.current_calls;
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->flush();
    GLINTFX_CHECK_EQ(context.current_calls, after_begin + 1);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(context.current_calls, after_begin + 2);
    renderer_2d_impl::destroy(renderer);
}

// S2b-fix1: the triangle path, against the fake card (the N1 review found it covered only by the
// container cell). The vertices are turned by the batch transform when the call is made, and the
// card gets one piece of three indices.
GLINTFX_TEST(renderer_2d_impl_a_triangle_call_reaches_the_card_at_its_pixel_positions) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 10.0, .y = 20.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 2.0, .y = 2.0},
    });
    const std::array<glintfx::gltfx_vertex_2d_world, 3> triangle{
        corner_at(1.0, 2.0), corner_at(3.0, 4.0), corner_at(5.0, 6.0)};
    renderer->fill_triangles(triangle, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    }
    GLINTFX_CHECK_EQ(first_draw_count(), 3);
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 12.0F);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 24.0F);
    GLINTFX_CHECK_EQ(sent_vertex(1, 0), 16.0F);
    GLINTFX_CHECK_EQ(sent_vertex(1, 1), 28.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 0), 20.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 1), 32.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_an_indexed_triangle_call_is_one_piece_of_all_its_indices) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const std::array<glintfx::gltfx_vertex_2d_world, 4> quad{
        corner_at(0.0, 0.0), corner_at(8.0, 0.0), corner_at(8.0, 8.0), corner_at(0.0, 8.0)};
    const std::array<std::uint32_t, 6> indices{0U, 1U, 2U, 0U, 2U, 3U};
    renderer->fill_indexed_triangles(quad, indices, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    }
    GLINTFX_CHECK_EQ(first_draw_count(), 6);
    GLINTFX_CHECK_EQ(sent_vertex(2, 0), 8.0F);
    GLINTFX_CHECK_EQ(sent_vertex(3, 1), 8.0F);
    renderer_2d_impl::destroy(renderer);
}

// M9 of the N1 review. A call with no frame open is dropped and counted BEFORE anything is
// converted or kept: it never asks for memory. (What it would store is thrown away by the next
// begin_frame() anyway - renderer_2d_impl.cpp, begin_frame() clears the pieces - so the memory it
// asks for is the one thing that tells the two apart.)
GLINTFX_TEST(renderer_2d_impl_a_triangle_call_with_no_frame_open_asks_for_no_memory) {
    reset();
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{
            true, 16, glintfx::draw2d::batch_allocator{&counting_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    reallocations = 0;
    const std::array<glintfx::gltfx_vertex_2d_world, 3> triangle{
        corner_at(0.0, 0.0), corner_at(4.0, 0.0), corner_at(0.0, 4.0)};
    renderer->fill_triangles(triangle, k_layer_0);
    GLINTFX_CHECK_EQ(reallocations, std::size_t{0});
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_dropped_outside_frame, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{0});
    }
    renderer_2d_impl::destroy(renderer);
}

// D1 of the clip-recorte plan, end to end. The clip table starts on the first piece drawn under a
// clip, so a piece drawn after push() needs the allocator's memory for it. The priming piece (drawn
// before the push) gives the piece store its room, so the only block refused is the clip table's:
// the clipped piece is dropped and counted in pieces_dropped_out_of_memory, the frame ends in
// out_of_memory, and the card receives the priming piece alone.
GLINTFX_TEST(renderer_2d_impl_a_refused_clip_table_drops_the_clipped_piece_and_paints_nothing) {
    reset();
    deny_growth = false;
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 16,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    renderer->push_clip(glintfx::gltfx_rect_screen{glintfx::gltfx_vec2_screen{10.0F, 5.0F},
                                                   glintfx::gltfx_vec2_screen{20.0F, 7.0F}});
    deny_growth = true;
    renderer->fill_rect(rect(0, 0, 40, 40), k_blue, k_layer_0);
    deny_growth = false;
    renderer->pop_clip();
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_submitted, std::uint64_t{2});
    GLINTFX_CHECK_EQ(last.pieces_dropped_out_of_memory, std::uint64_t{1});
    GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK(ends_add_up(last));
    int painted_vertices = 0;
    for (const int count : card.draw_counts) {
        painted_vertices += count;
    }
    GLINTFX_CHECK_EQ(card.draw_counts.size(), std::size_t{1});
    GLINTFX_CHECK_EQ(painted_vertices, first_draw_count());
    renderer_2d_impl::destroy(renderer);
}

// M10 of the N1 review. The pixel vertices of a triangle call need memory of their own; when it
// cannot grow, the call is counted as dropped for lack of memory, and that is the frame's error.
GLINTFX_TEST(renderer_2d_impl_a_triangle_call_that_finds_no_memory_is_counted_and_is_the_error) {
    reset();
    deny_growth = false;
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 16,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    deny_growth = true;
    const std::array<glintfx::gltfx_vertex_2d_world, 3> triangle{
        corner_at(0.0, 0.0), corner_at(4.0, 0.0), corner_at(0.0, 4.0)};
    renderer->fill_triangles(triangle, k_layer_0);
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_submitted, std::uint64_t{1});
    GLINTFX_CHECK_EQ(last.pieces_dropped_out_of_memory, std::uint64_t{1});
    GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(ends_add_up(last));
    renderer_2d_impl::destroy(renderer);
}

// S2b-fix1 (I-7 of the N1 review): a piece whose pixel position is out of the range the vertex
// program can scale is REFUSED and counted as pixel_position_out_of_range, never sent to the card
// to become an infinity there. The triangle path
// and the quad path both; a refusal is not an error of the frame.
GLINTFX_TEST(renderer_2d_impl_a_pixel_position_out_of_range_is_refused_on_both_paths) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const std::array<glintfx::gltfx_vertex_2d_world, 3> far{
        corner_at(0.0, 0.0), corner_at(1.0e39, 0.0), corner_at(0.0, 4.0)};
    renderer->fill_triangles(far, k_layer_0);
    renderer->fill_rect(rect(1.0e39, 0, 1, 1), k_red, k_layer_0);
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 1.0e300, .y = 1.0e300},
    });
    renderer->fill_quad(glintfx::gltfx_quad_world{{0, 0}, {1.0e10, 0}, {1, 1}, {0, 1}}, k_red,
                        k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{3});
        GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{3});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_pixel_position_out_of_range,
                         std::uint64_t{3});
        GLINTFX_CHECK(report.value().first_refusal ==
                      glintfx::gltfx_draw_2d_refusal::pixel_position_out_of_range);
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

// The value refusals come first: a NaN corner is not_a_number even where the transform would also
// carry it past the float range.
GLINTFX_TEST(renderer_2d_impl_a_value_refusal_comes_before_the_pixel_position) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const std::array<glintfx::gltfx_vertex_2d_world, 3> both{
        corner_at(std::numeric_limits<double>::quiet_NaN(), 0.0), corner_at(1.0e39, 0.0),
        corner_at(0.0, 4.0)};
    renderer->fill_triangles(both, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK(report.value().first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number);
        GLINTFX_CHECK_EQ(report.value().pieces_refused_pixel_position_out_of_range,
                         std::uint64_t{0});
    }
    renderer_2d_impl::destroy(renderer);
}

// S2b-fix1 (I-7): the edge of the pixel range, on a surface 1 pixel wide and 1 high (the worst case
// of the derivation in quad_vertices.cpp). A vertex at the edge is drawn, and the two lines of the
// vertex program, run on the vertex the card receives with the viewport it receives, stay finite;
// one double past the edge, the call is refused by name. The two lines are checked word for word,
// so a change to them breaks this test before it silently breaks the bound.
GLINTFX_TEST(renderer_2d_impl_the_edge_of_the_pixel_range_keeps_the_vertex_program_finite) {
    const std::string_view program = glintfx::draw2d::embedded_vertex_shader_source();
    GLINTFX_CHECK(program.find("a_position.x / u_viewport_pixels.x * 2.0 - 1.0") !=
                  std::string_view::npos);
    GLINTFX_CHECK(program.find("1.0 - a_position.y / u_viewport_pixels.y * 2.0") !=
                  std::string_view::npos);
    reset();
    context.width = 1;
    context.height = 1;
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    // Written from the derivation, not the code: 3 ULP of 2^103 below FLT_MAX / 2 (S2b-fix2, F-3).
    const double edge =
        0.5 * static_cast<double>(std::numeric_limits<float>::max()) - 3.0 * std::ldexp(1.0, 103);
    const double past = std::nextafter(edge, std::numeric_limits<double>::infinity());
    const std::array<glintfx::gltfx_vertex_2d_world, 3> at_the_edge{
        corner_at(0.0, 0.0), corner_at(edge, 0.0), corner_at(0.0, edge)};
    const std::array<glintfx::gltfx_vertex_2d_world, 3> past_the_edge{
        corner_at(0.0, 0.0), corner_at(past, 0.0), corner_at(0.0, 1.0)};
    renderer->fill_triangles(at_the_edge, k_layer_0);
    renderer->fill_triangles(past_the_edge, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_pixel_position_out_of_range,
                         std::uint64_t{1});
        GLINTFX_CHECK(report.value().first_refusal ==
                      glintfx::gltfx_draw_2d_refusal::pixel_position_out_of_range);
    }
    const float width = card.viewport_uniform.first;
    const float height = card.viewport_uniform.second;
    GLINTFX_CHECK_EQ(width, 1.0F);
    GLINTFX_CHECK_EQ(height, 1.0F);
    const float x = sent_vertex(1, 0);
    const float y = sent_vertex(2, 1);
    GLINTFX_CHECK(std::isfinite(x) && x > 1.0e38F);
    GLINTFX_CHECK(std::isfinite(y) && y > 1.0e38F);
    GLINTFX_CHECK(std::isfinite(x / width * 2.0F - 1.0F));
    GLINTFX_CHECK(std::isfinite(1.0F - y / height * 2.0F));
    renderer_2d_impl::destroy(renderer);
}

// R2D-TEXTURE, fatia T3 (D-W8-288, texture_2d.hpp LIFETIME): a texture destroyed while its renderer
// has a frame open is released when the frame ends, AFTER its last draw, and its destruction sends
// nothing (it is not a barrier: a piece of a lower layer submitted after it is still painted under
// the piece submitted before it). An abandoned frame releases at the next begin_frame(), a
// destroyed renderer before it goes; outside a frame the release is at once, after the context. A
// release whose context fails deletes nothing and says so (texture_release_failed). The records are
// built by hand: the release does not depend on how a texture was made (texture_upload_test).
namespace {

std::vector<GLuint> deleted_textures;

void GLINTFX_GL_APIENTRY f_delete_textures(GLsizei n, const GLuint *names) {
    GLINTFX_COUNT();
    for (GLsizei i = 0; i < n; ++i) {
        card.calls.emplace_back("delete_texture");
        deleted_textures.push_back(names[i]);
    }
}

renderer_2d_impl *make_with_textures() {
    gl_function_table table = fake_table();
    table.glDeleteTextures = &f_delete_textures;
    auto created = renderer_2d_impl::create(fake_host(), table, renderer_2d_options{true, 16});
    GLINTFX_CHECK(created.has_value());
    return created.has_value() ? created.value() : nullptr;
}

// A texture of `renderer`, GL name `name`, as the making leaves it (texture_upload.hpp).
[[nodiscard]] glintfx::texture_2d_impl *texture_of(renderer_2d_impl *renderer, GLuint name) {
    return new glintfx::texture_2d_impl{
        .access = renderer->texture_access(),
        .gl_name = name,
        .width = 2U,
        .height = 2U,
        .filter = glintfx::gltfx_texture_filter::linear,
        .reduced_levels = 0U,
    };
}

// Where `name` sits in the order of the calls the card saw; -1 when it is not there.
[[nodiscard]] int position_of(const std::string &name, bool last) {
    int found = -1;
    for (std::size_t i = 0; i < card.calls.size(); ++i) {
        if (card.calls[i] == name) {
            found = static_cast<int>(i);
            if (!last) {
                return found;
            }
        }
    }
    return found;
}

std::vector<std::string> release_events;

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void capture_release_event(void *, const glintfx::gltfx_log_event &event) noexcept {
    release_events.emplace_back(event.name());
}

// Arms the capture for one case and disarms it at the end, even when a check fails.
struct armed_release_log {
    armed_release_log() {
        release_events.clear();
        glintfx::gltfx_log_set_sink(glintfx::gltfx_log_sink{&capture_release_event, nullptr,
                                                            glintfx::gltfx_log_severity::trace});
    }
    ~armed_release_log() { glintfx::gltfx_log_set_sink(glintfx::gltfx_log_sink{}); }
    armed_release_log(const armed_release_log &) = delete;
    armed_release_log &operator=(const armed_release_log &) = delete;
};

constexpr glintfx::gltfx_draw_layer k_layer_1{1};

} // namespace

GLINTFX_TEST(renderer_2d_impl_a_texture_destroyed_in_a_frame_is_released_after_the_last_draw) {
    reset();
    deleted_textures.clear();
    renderer_2d_impl *renderer = make_with_textures();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(10.0, 10.0, 10.0, 10.0), k_red, k_layer_1);
    glintfx::draw2d::release_texture_object(texture_of(renderer, 77U));
    GLINTFX_CHECK(card.calls.empty() || position_of("draw", false) < 0);
    GLINTFX_CHECK(deleted_textures.empty());
    // Submitted AFTER the destruction, in a LOWER layer: with no barrier, it is painted first.
    renderer->fill_rect(rect(12.0, 12.0, 10.0, 10.0), k_blue, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(card.draw_counts.size(), std::size_t{1});
    GLINTFX_CHECK_EQ(sent(0, 6), 1.0F); // the blue piece (layer 0) first
    GLINTFX_CHECK_EQ(sent(1, 4), 1.0F); // the red piece (layer 1) over it
    GLINTFX_CHECK_EQ(deleted_textures.size(), std::size_t{1});
    GLINTFX_CHECK(!deleted_textures.empty() && deleted_textures.front() == 77U);
    GLINTFX_CHECK(position_of("delete_texture", false) > position_of("draw", true));
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_texture_held_by_an_abandoned_frame_is_released_at_the_next_one) {
    reset();
    deleted_textures.clear();
    renderer_2d_impl *renderer = make_with_textures();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    glintfx::draw2d::release_texture_object(texture_of(renderer, 78U));
    GLINTFX_CHECK(deleted_textures.empty());
    const int current_before = context.current_calls;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    GLINTFX_CHECK_EQ(deleted_textures.size(), std::size_t{1});
    GLINTFX_CHECK(context.current_calls > current_before);
    (void)renderer->finish_frame();
    GLINTFX_CHECK_EQ(deleted_textures.size(), std::size_t{1}); // released once, not twice
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_destroying_the_renderer_releases_the_textures_it_holds) {
    reset();
    deleted_textures.clear();
    renderer_2d_impl *renderer = make_with_textures();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    glintfx::draw2d::release_texture_object(texture_of(renderer, 79U));
    GLINTFX_CHECK(deleted_textures.empty());
    renderer_2d_impl::destroy(renderer);
    GLINTFX_CHECK_EQ(deleted_textures.size(), std::size_t{1});
    GLINTFX_CHECK(!deleted_textures.empty() && deleted_textures.front() == 79U);
}

GLINTFX_TEST(renderer_2d_impl_a_texture_destroyed_outside_a_frame_is_released_at_once) {
    reset();
    deleted_textures.clear();
    renderer_2d_impl *renderer = make_with_textures();
    const int current_before = context.current_calls;
    glintfx::draw2d::release_texture_object(texture_of(renderer, 80U));
    GLINTFX_CHECK_EQ(deleted_textures.size(), std::size_t{1});
    GLINTFX_CHECK(context.current_calls > current_before);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_release_whose_context_fails_deletes_nothing_and_says_so) {
    reset();
    deleted_textures.clear();
    const armed_release_log log;
    renderer_2d_impl *renderer = make_with_textures();
    // Outside a frame: at once, after the context, which fails.
    context.fail_current = true;
    glintfx::draw2d::release_texture_object(texture_of(renderer, 81U));
    GLINTFX_CHECK(deleted_textures.empty());
    GLINTFX_CHECK_EQ(release_events.size(), std::size_t{1});
    // In a frame: held, and released at the end of the frame, whose context fails as well.
    context.fail_current = false;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    glintfx::draw2d::release_texture_object(texture_of(renderer, 82U));
    context.fail_current = true;
    (void)renderer->finish_frame();
    GLINTFX_CHECK(deleted_textures.empty());
    GLINTFX_CHECK_EQ(release_events.size(), std::size_t{2});
    GLINTFX_CHECK(!release_events.empty() && release_events.back() == "texture_release_failed");
    context.fail_current = false;
    renderer_2d_impl::destroy(renderer);
}

// R2D-TEXTURE, fatia T3, etapa C: update_texture() in an open frame writes the texture and sends
// nothing (the piece queued before it is drawn at finish_frame(), after the writing); a texture of
// another renderer, and one made without updatable, are refused by name, before any GL call; and
// an empty update succeeds with no GL call at all.
namespace {

void GLINTFX_GL_APIENTRY f_tex_sub_image(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum,
                                         GLenum, const void *) {
    GLINTFX_COUNT();
    card.calls.emplace_back("tex_sub_image");
}

renderer_2d_impl *make_with_updates() {
    gl_function_table table = fake_table();
    table.glDeleteTextures = &f_delete_textures;
    table.glTexSubImage2D = &f_tex_sub_image;
    auto created = renderer_2d_impl::create(fake_host(), table, renderer_2d_options{true, 16});
    GLINTFX_CHECK(created.has_value());
    return created.has_value() ? created.value() : nullptr;
}

// A record like texture_of()'s, made with gltfx_texture_2d_desc::updatable.
[[nodiscard]] glintfx::texture_2d_impl *updatable_texture_of(renderer_2d_impl *renderer,
                                                             GLuint name) {
    return new glintfx::texture_2d_impl{
        .access = renderer->texture_access(),
        .gl_name = name,
        .width = 2U,
        .height = 2U,
        .filter = glintfx::gltfx_texture_filter::linear,
        .reduced_levels = 0U,
        .updatable = true,
    };
}

const std::array<std::byte, 4> k_one_red_texel{std::byte{255}, std::byte{0}, std::byte{0},
                                               std::byte{255}};

[[nodiscard]] glintfx::gltfx_image_view one_texel() {
    return glintfx::gltfx_image_view{
        .pixels = std::span<const std::byte>(k_one_red_texel.data(), k_one_red_texel.size()),
        .width = 1,
        .height = 1,
        .bytes_per_row = 4,
        .pixel_format = glintfx::gltfx_pixel_format::rgba8_srgb_straight};
}

// The same texel, as an image with no width: an empty update.
[[nodiscard]] glintfx::gltfx_image_view no_width() {
    return glintfx::gltfx_image_view{
        .pixels = std::span<const std::byte>(k_one_red_texel.data(), k_one_red_texel.size()),
        .width = 0,
        .height = 1,
        .bytes_per_row = 4,
        .pixel_format = glintfx::gltfx_pixel_format::rgba8_srgb_straight};
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_an_update_in_an_open_frame_sends_nothing) {
    reset();
    renderer_2d_impl *renderer = make_with_updates();
    glintfx::texture_2d_impl *texture = updatable_texture_of(renderer, 91U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(10.0, 10.0, 10.0, 10.0), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->update_texture(texture, 0U, 0U, one_texel()).has_value());
    GLINTFX_CHECK(position_of("tex_sub_image", false) >= 0);
    GLINTFX_CHECK(position_of("draw", false) < 0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(position_of("draw", false) > position_of("tex_sub_image", false));
    glintfx::draw2d::release_texture_object(texture); // no frame open: released at once
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_an_update_of_a_texture_of_another_renderer_is_refused) {
    reset();
    renderer_2d_impl *mine = make_with_updates();
    renderer_2d_impl *other = make_with_updates();
    glintfx::texture_2d_impl *texture = updatable_texture_of(other, 92U);
    const int calls_before = card.gl_calls;
    const glintfx::gltfx_rslt<void> refused = mine->update_texture(texture, 0U, 0U, one_texel());
    GLINTFX_CHECK(refused.has_error() && refused.err().code() == gltfx_err_code::invalid_argument &&
                  refused.err().rejected_value() == "texture");
    GLINTFX_CHECK_EQ(card.gl_calls, calls_before);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(other);
    renderer_2d_impl::destroy(mine);
}

GLINTFX_TEST(renderer_2d_impl_an_update_of_a_texture_made_without_updatable_is_refused) {
    reset();
    renderer_2d_impl *renderer = make_with_updates();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 93U);
    const int calls_before = card.gl_calls;
    const glintfx::gltfx_rslt<void> refused =
        renderer->update_texture(texture, 0U, 0U, one_texel());
    GLINTFX_CHECK(refused.has_error() && refused.err().code() == gltfx_err_code::invalid_argument &&
                  refused.err().rejected_value() == "updatable");
    GLINTFX_CHECK_EQ(card.gl_calls, calls_before);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// Decided in the tenth consultation: an empty update succeeds and does nothing, so no GL call is
// made (no texel written, the context not made current).
GLINTFX_TEST(renderer_2d_impl_an_empty_update_succeeds_with_no_gl_call) {
    reset();
    renderer_2d_impl *renderer = make_with_updates();
    glintfx::texture_2d_impl *texture = updatable_texture_of(renderer, 94U);
    const int calls_before = card.gl_calls;
    GLINTFX_CHECK(renderer->update_texture(texture, 2U, 0U, no_width()).has_value());
    GLINTFX_CHECK_EQ(card.gl_calls, calls_before);
    GLINTFX_CHECK(position_of("tex_sub_image", false) < 0);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}
// The memory of the options is the memory of the update (R2D-TEXTURE, Emenda 23, item 7): the
// renderer's own allocator takes the texels of update_texture(). Armed after the renderer is made,
// the update is refused out_of_memory and nothing reaches the card.
GLINTFX_TEST(renderer_2d_impl_an_update_with_the_options_memory_armed_is_out_of_memory) {
    reset();
    deny_growth = false;
    gl_function_table table = fake_table();
    table.glDeleteTextures = &f_delete_textures;
    table.glTexSubImage2D = &f_tex_sub_image;
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 16,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.has_value() ? created.value() : nullptr;
    glintfx::texture_2d_impl *texture = updatable_texture_of(renderer, 95U);
    deny_growth = true;
    const glintfx::gltfx_rslt<void> refused =
        renderer->update_texture(texture, 0U, 0U, one_texel());
    deny_growth = false;
    GLINTFX_CHECK(refused.has_error() && refused.err().code() == gltfx_err_code::out_of_memory);
    GLINTFX_CHECK(position_of("tex_sub_image", false) < 0);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// R2D-SHAPES, fatia S3: stroke_line() in the frame machine. One call is one piece: its outline, a
// fan of triangles, reaches the card at its pixel positions; a refusal is counted once with its
// reason, in the order of the vocabulary; with no frame open, it is counted outside the frame; a
// line of zero thickness is a piece of zero area, drawn. Expected values by hand (axis-aligned).
namespace {

[[nodiscard]] glintfx::gltfx_line_style line_style(double thickness, glintfx::gltfx_line_cap cap) {
    glintfx::gltfx_line_style style;
    style.stroke.thickness = thickness;
    style.cap = cap;
    return style;
}

constexpr glintfx::gltfx_segment_world k_line{{10.0, 10.0}, {50.0, 10.0}};

[[nodiscard]] glintfx::gltfx_line_cap unknown_line_cap() {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    return static_cast<glintfx::gltfx_line_cap>(9);
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_a_line_reaches_the_card_as_its_outline) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_line(k_line, line_style(4.0, glintfx::gltfx_line_cap::flat), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK_EQ(first_draw_count(), 6);
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 10.0F);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 12.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 0), 50.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 1), 8.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_line_refusal_is_counted_once_with_its_reason) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const double not_a_number = std::numeric_limits<double>::quiet_NaN();
    renderer->stroke_line(k_line, line_style(not_a_number, glintfx::gltfx_line_cap::flat), k_red,
                          k_layer_0);
    renderer->stroke_line(k_line, line_style(4.0, unknown_line_cap()), k_red, k_layer_0);
    renderer->stroke_line(k_line, line_style(-1.0, glintfx::gltfx_line_cap::flat), k_red,
                          k_layer_0);
    const glintfx::gltfx_segment_world far{{1.0e39, 0.0}, {2.0e39, 0.0}};
    renderer->stroke_line(far, line_style(4.0, glintfx::gltfx_line_cap::rounded), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        const glintfx::gltfx_frame_2d_report &r = report.value();
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{4});
        GLINTFX_CHECK_EQ(r.pieces_refused, std::uint64_t{4});
        GLINTFX_CHECK_EQ(r.pieces_refused_not_a_number, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused_unknown_option, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused_negative_size, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused_pixel_position_out_of_range, std::uint64_t{1});
        GLINTFX_CHECK(r.first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number);
        GLINTFX_CHECK(ends_add_up(r));
    }
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_line_with_no_frame_open_is_counted_outside_the_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->stroke_line(k_line, line_style(4.0, glintfx::gltfx_line_cap::flat), k_red, k_layer_0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_dropped_outside_frame, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{0});
    }
    renderer_2d_impl::destroy(renderer);
}

// S3-fix1 (I-2 of the N1 review): the line is placed by the batch transform in force. Expected
// values by the geometry, not read from the code: the world line runs at y = 10 from x = 10 to
// x = 50; the batch scales by 2, so its ends land at (20, 20) and (100, 20); in pixel unit the
// thickness 4 stays 4 on the screen, half of it (2 px) on each side of y = 20, so the flat outline
// starts at (20, 22) and its third point is (100, 18).
GLINTFX_TEST(renderer_2d_impl_a_line_is_placed_by_the_batch_transform_in_force) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 2.0, .y = 2.0},
    });
    glintfx::gltfx_line_style style = line_style(4.0, glintfx::gltfx_line_cap::flat);
    style.stroke.unit = glintfx::gltfx_stroke_unit::pixel;
    renderer->stroke_line(k_line, style, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(first_draw_count(), 6);
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 20.0F);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 22.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 0), 100.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 1), 18.0F);
    renderer_2d_impl::destroy(renderer);
}

// R2D-SHAPES S4: stroke_rect() through the frame machine. One call is one piece of the triangles of
// its outline (24 indices with a hole, 6 without), refused whole and counted once with its reason,
// in the order of the vocabulary; with no frame open, it is counted outside the frame. Expected
// values by hand (the outline of stroke_rect_geometry_test: x = 10, y = 10, width 40, height 20,
// thickness 4, centered: outer (8,8) to (52,32), inner (12,12) to (48,28)).
namespace {

[[nodiscard]] glintfx::gltfx_rect_outline_style outline_style(double thickness,
                                                              glintfx::gltfx_stroke_align align) {
    return glintfx::gltfx_rect_outline_style{
        glintfx::gltfx_stroke{thickness, glintfx::gltfx_stroke_unit::world}, align};
}

[[nodiscard]] glintfx::gltfx_stroke_align unknown_stroke_align() {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    return static_cast<glintfx::gltfx_stroke_align>(9);
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_a_rect_outline_reaches_the_card_as_four_trapezoids) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_rect(rect(10.0, 10.0, 40.0, 20.0),
                          outline_style(4.0, glintfx::gltfx_stroke_align::centered), k_red,
                          k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK_EQ(first_draw_count(), 24);
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 8.0F);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 8.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 0), 52.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 1), 32.0F);
    GLINTFX_CHECK_EQ(sent_vertex(4, 0), 12.0F);
    GLINTFX_CHECK_EQ(sent_vertex(6, 1), 28.0F);
    renderer_2d_impl::destroy(renderer);
}

// The batch transform in force carries the outline (world unit): zoom 2, moved by (100, 50), so the
// outer top-left corner (8, 8) lands on (116, 66) and the inner one (12, 12) on (124, 74).
GLINTFX_TEST(renderer_2d_impl_a_rect_outline_is_carried_by_the_batch_transform) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 100.0, .y = 50.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 2.0, .y = 2.0},
    });
    renderer->stroke_rect(rect(10.0, 10.0, 40.0, 20.0),
                          outline_style(4.0, glintfx::gltfx_stroke_align::centered), k_red,
                          k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(first_draw_count(), 24);
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 116.0F);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 66.0F);
    GLINTFX_CHECK_EQ(sent_vertex(4, 0), 124.0F);
    GLINTFX_CHECK_EQ(sent_vertex(4, 1), 74.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_rect_outline_without_a_hole_is_one_quad) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_rect(rect(10.0, 10.0, 6.0, 20.0),
                          outline_style(4.0, glintfx::gltfx_stroke_align::inside), k_red,
                          k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(first_draw_count(), 6);
    GLINTFX_CHECK_EQ(sent_vertex(2, 0), 16.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 1), 30.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_rect_outline_refusal_is_counted_once_with_its_reason) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const double not_a_number = std::numeric_limits<double>::quiet_NaN();
    renderer->stroke_rect(rect(10.0, 10.0, 40.0, 20.0),
                          outline_style(not_a_number, glintfx::gltfx_stroke_align::centered), k_red,
                          k_layer_0);
    renderer->stroke_rect(rect(10.0, 10.0, 40.0, 20.0), outline_style(4.0, unknown_stroke_align()),
                          k_red, k_layer_0);
    renderer->stroke_rect(rect(10.0, 10.0, -1.0, 20.0),
                          outline_style(4.0, glintfx::gltfx_stroke_align::centered), k_red,
                          k_layer_0);
    renderer->stroke_rect(rect(1.0e39, 0.0, 40.0, 20.0),
                          outline_style(4.0, glintfx::gltfx_stroke_align::centered), k_red,
                          k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        const glintfx::gltfx_frame_2d_report &r = report.value();
        GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{4});
        GLINTFX_CHECK_EQ(r.pieces_refused, std::uint64_t{4});
        GLINTFX_CHECK_EQ(r.pieces_refused_not_a_number, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused_unknown_option, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused_negative_size, std::uint64_t{1});
        GLINTFX_CHECK_EQ(r.pieces_refused_pixel_position_out_of_range, std::uint64_t{1});
        GLINTFX_CHECK(r.first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number);
        GLINTFX_CHECK(ends_add_up(r));
    }
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

// S4-fix1 (revisao N1 da S4, IMPORTANTE-3): the outline is painted in ITS layer. A red outline in
// layer 1, then a blue square in layer 0 submitted after it: the square is painted first (its
// first vertex is the first sent), and the outline's first vertex comes after its four.
GLINTFX_TEST(renderer_2d_impl_a_rect_outline_is_painted_in_its_layer) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_rect(rect(10.0, 10.0, 40.0, 20.0),
                          outline_style(4.0, glintfx::gltfx_stroke_align::centered), k_red,
                          glintfx::gltfx_draw_layer{1});
    renderer->fill_rect(rect(12.0, 12.0, 10.0, 10.0), k_blue, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(sent_vertex(0, 6), 1.0F); // the blue square (layer 0) first
    GLINTFX_CHECK_EQ(sent_vertex(4, 4), 1.0F); // then the red outline (layer 1), over it
    GLINTFX_CHECK_EQ(sent_vertex(4, 6), 0.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_rect_outline_with_no_frame_open_is_counted_outside_the_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->stroke_rect(rect(10.0, 10.0, 40.0, 20.0),
                          outline_style(4.0, glintfx::gltfx_stroke_align::centered), k_red,
                          k_layer_0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_dropped_outside_frame, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{0});
    }
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_line_of_zero_thickness_is_a_drawn_piece_of_zero_area) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_line(k_line, line_style(0.0, glintfx::gltfx_line_cap::flat), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{0});
    }
    GLINTFX_CHECK_EQ(first_draw_count(), 6);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 10.0F);
    GLINTFX_CHECK_EQ(sent_vertex(2, 1), 10.0F);
    renderer_2d_impl::destroy(renderer);
}

// ---- R2D-TEXTURE T4b-B1: draw_texture() and draw_texture_quad() in the frame machine ----------

namespace {

using glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_texture_mirror;
using glintfx::gltfx_texture_paint;

constexpr double k_nan = std::numeric_limits<double>::quiet_NaN();
constexpr double k_far = 1.0e39; // past the pixel range the vertex program can scale
constexpr float k_float_nan = std::numeric_limits<float>::quiet_NaN();
constexpr float k_float_inf = std::numeric_limits<float>::infinity();

// The paint of a region of a texture: `source` in texels, the mirror, the tint (white, the
// default, when not given).
gltfx_texture_paint paint_of(glintfx::gltfx_rect_texel source,
                             gltfx_texture_mirror mirror = gltfx_texture_mirror::none,
                             gltfx_rgba tint = gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}) {
    return gltfx_texture_paint{glintfx::gltfx_texture_region{source, mirror}, tint};
}

// The whole of a texture of texture_of(): 2 texels square.
glintfx::gltfx_rect_texel whole() { return glintfx::gltfx_rect_texel{{0.0, 0.0}, {2.0, 2.0}}; }

// A trapezoid whose diagonals cross two thirds of the way from its top corners, so the weights of
// projective_quad.hpp are 1 / (2 (1 - 2/3)) = 1.5 at the top and 1 / (2 (2/3)) = 0.75 at the
// bottom (worked by hand, not by the code under test).
glintfx::gltfx_quad_world trapezoid() {
    return glintfx::gltfx_quad_world{{0.0, 0.0}, {4.0, 0.0}, {3.0, 2.0}, {1.0, 2.0}};
}

// Three corners on one line: no projective mapping.
glintfx::gltfx_quad_world collinear(double scale) {
    return glintfx::gltfx_quad_world{{0.0, 0.0}, {scale, 0.0}, {2.0 * scale, 0.0}, {0.0, 1.0}};
}

// One textured call alone in a frame: the reason the report gives (none when it was drawn). A frame
// that ended in an error answers a value no row expects.
template <typename Call>
gltfx_draw_2d_refusal reason_of_one(renderer_2d_impl *renderer, const Call &call) {
    renderer->begin_frame(gltfx_frame_2d_desc{});
    call();
    const auto report = renderer->finish_frame();
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the value no row expects
    const auto no_row = static_cast<gltfx_draw_2d_refusal>(255);
    return report.has_value() ? report.value().first_refusal : no_row;
}

// The k-th vertex sent compared with a value, within a millionth (the weights are computed in
// double and stored as float).
bool sent_near(std::size_t vertex, std::size_t field, float expected) {
    return std::fabs(sent_vertex(vertex, field) - expected) <= 1.0e-6F;
}

} // namespace

// A textured rectangle reaches the card as one quad: its texture bound to unit 0 for its draw call,
// u_textured 1 and the sampler on unit 0, the coordinates by role with q = 1, the default tint
// opaque white; and GL is left with no texture bound (the closed list).
GLINTFX_TEST(renderer_2d_impl_a_textured_rect_is_drawn_with_its_texture_on_unit_0) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(texture, paint_of(whole()), rect(10, 20, 30, 40), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().draw_calls, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().texture_switches, std::uint64_t{1});
    }
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{77U}));
    GLINTFX_CHECK((card.textured_at_draw == std::vector<int>{1}));
    GLINTFX_CHECK_EQ(card.texture_unit_uniform, 0);
    GLINTFX_CHECK_EQ(card.bound_texture, GLuint{0});
    GLINTFX_CHECK(sent_vertex(0, 0) == 10.0F && sent_vertex(0, 1) == 20.0F);
    GLINTFX_CHECK(sent_vertex(2, 0) == 40.0F && sent_vertex(2, 1) == 60.0F);
    const std::array<std::array<float, 3>, 4> reads{
        {{0.0F, 0.0F, 1.0F}, {1.0F, 0.0F, 1.0F}, {1.0F, 1.0F, 1.0F}, {0.0F, 1.0F, 1.0F}}};
    int corners_right = 0;
    for (std::size_t corner = 0; corner < 4; ++corner) {
        corners_right += sent_vertex(corner, 2) == reads[corner][0] &&
                                 sent_vertex(corner, 3) == reads[corner][1] &&
                                 sent_vertex(corner, 8) == reads[corner][2]
                             ? 1
                             : 0;
    }
    GLINTFX_CHECK_EQ(corners_right, 4);
    GLINTFX_CHECK(sent_vertex(0, 4) == 1.0F && sent_vertex(0, 5) == 1.0F &&
                  sent_vertex(0, 6) == 1.0F && sent_vertex(0, 7) == 1.0F);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// The region and the mirror say where each corner reads: the right column of a 2 x 2 texture,
// flipped left to right, puts its right edge (u = 1) on the top-left corner.
GLINTFX_TEST(renderer_2d_impl_the_region_and_the_mirror_say_where_each_corner_reads) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(texture,
                           paint_of(glintfx::gltfx_rect_texel{{1.0, 0.0}, {1.0, 2.0}},
                                    gltfx_texture_mirror::flip_left_right),
                           rect(0, 0, 8, 8), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(sent_vertex(0, 2) == 1.0F && sent_vertex(0, 3) == 0.0F); // top_left
    GLINTFX_CHECK(sent_vertex(1, 2) == 0.5F && sent_vertex(1, 3) == 0.0F); // top_right
    GLINTFX_CHECK(sent_vertex(2, 2) == 0.5F && sent_vertex(2, 3) == 1.0F); // bottom_right
    GLINTFX_CHECK(sent_vertex(3, 2) == 1.0F && sent_vertex(3, 3) == 1.0F); // bottom_left
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// The tint is the color of the piece, stored premultiplied like every color.
GLINTFX_TEST(renderer_2d_impl_the_tint_is_the_color_stored_premultiplied) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(
        texture, paint_of(whole(), gltfx_texture_mirror::none, gltfx_rgba{1.0F, 0.5F, 0.25F, 0.5F}),
        rect(0, 0, 8, 8), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(sent_vertex(0, 4) == 0.5F && sent_vertex(0, 5) == 0.25F &&
                  sent_vertex(0, 6) == 0.125F && sent_vertex(0, 7) == 0.5F);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// D-W8-13, D-W8-292: a textured piece between two untextured ones is three draw calls in paint
// order, and two texture switches (to the texture, and back to none).
GLINTFX_TEST(
    renderer_2d_impl_a_texture_between_two_untextured_pieces_is_three_calls_and_two_switches) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->draw_texture(texture, paint_of(whole()), rect(1, 0, 1, 1), k_layer_0);
    renderer->fill_rect(rect(2, 0, 1, 1), k_blue, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().draw_calls, std::uint64_t{3});
        GLINTFX_CHECK_EQ(report.value().texture_switches, std::uint64_t{2});
    }
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{0U, 77U, 0U}));
    GLINTFX_CHECK((card.textured_at_draw == std::vector<int>{0, 1, 0}));
    GLINTFX_CHECK_EQ(sent(0, 4), 1.0F); // red first
    GLINTFX_CHECK_EQ(sent(2, 6), 1.0F); // blue last
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// Textures A, B, A are three draw calls in that order, never merged across B; a fourth piece with
// A extends the last call.
GLINTFX_TEST(renderer_2d_impl_textures_a_b_a_are_three_draw_calls_in_order) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *first = texture_of(renderer, 77U);
    glintfx::texture_2d_impl *second = texture_of(renderer, 78U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(first, paint_of(whole()), rect(0, 0, 1, 1), k_layer_0);
    renderer->draw_texture(second, paint_of(whole()), rect(1, 0, 1, 1), k_layer_0);
    renderer->draw_texture(first, paint_of(whole()), rect(2, 0, 1, 1), k_layer_0);
    renderer->draw_texture(first, paint_of(whole()), rect(3, 0, 1, 1), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().draw_calls, std::uint64_t{3});
        GLINTFX_CHECK_EQ(report.value().texture_switches, std::uint64_t{3});
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{4});
    }
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{77U, 78U, 77U}));
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{6, 6, 12}));
    glintfx::draw2d::release_texture_object(second);
    glintfx::draw2d::release_texture_object(first);
    renderer_2d_impl::destroy(renderer);
}

// A textured piece takes its place in the paint order (layer, then submission) like any other.
GLINTFX_TEST(renderer_2d_impl_a_textured_piece_is_painted_in_its_layer) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(texture, paint_of(whole()), rect(0, 0, 1, 1),
                           glintfx::gltfx_draw_layer{5});
    renderer->fill_rect(rect(1, 0, 1, 1), k_red, glintfx::gltfx_draw_layer{1});
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{0U, 77U}));
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// Every flush starts from no texture and u_textured at 0 (a uniform keeps its value in the program
// between flushes): an untextured piece after a flush that ended textured is drawn untextured, and
// that flush makes no switch.
GLINTFX_TEST(renderer_2d_impl_each_flush_starts_with_no_texture_and_u_textured_at_zero) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(texture, paint_of(whole()), rect(0, 0, 1, 1), k_layer_0);
    renderer->flush();
    renderer->fill_rect(rect(1, 0, 1, 1), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().texture_switches, std::uint64_t{1});
    }
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{77U, 0U}));
    GLINTFX_CHECK((card.textured_at_draw == std::vector<int>{1, 0}));
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// A flush the card refuses adds none of its draw calls and none of its texture switches to the
// report, and its pieces count as a graphics failure; the flush before it keeps its counts
// (D-W8-581, the decision of D-W8-548). The refused draw call did reach the fake card: the counts
// leave it out by decision, not because it was never made.
GLINTFX_TEST(renderer_2d_impl_a_refused_flush_adds_no_draw_call_and_no_switch) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *first = texture_of(renderer, 77U);
    glintfx::texture_2d_impl *second = texture_of(renderer, 78U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(first, paint_of(whole()), rect(0, 0, 1, 1), k_layer_0);
    renderer->fill_rect(rect(1, 0, 1, 1), k_red, k_layer_0);
    renderer->flush(); // accepted: two draw calls, two switches (to the texture, back to none)
    card.error_from_draw = k_invalid_operation;
    renderer->draw_texture(second, paint_of(whole()), rect(2, 0, 1, 1), k_layer_0);
    const auto report = renderer->finish_frame(); // refused: its one call and one switch
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.draw_calls, std::uint64_t{2});
    GLINTFX_CHECK_EQ(last.texture_switches, std::uint64_t{2});
    GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{2});
    GLINTFX_CHECK_EQ(last.pieces_dropped_graphics_failure, std::uint64_t{1});
    GLINTFX_CHECK(ends_add_up(last));
    GLINTFX_CHECK(report.has_error());
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{77U, 0U, 78U}));
    glintfx::draw2d::release_texture_object(second);
    glintfx::draw2d::release_texture_object(first);
    renderer_2d_impl::destroy(renderer);
}

namespace {

// One textured call of the refusal tables, and the reason it must give (T4b-B1-fix1, D-W8-498:
// the tables live here, so each test stays within the limits of GL-17).
struct rect_case {
    const glintfx::texture_2d_impl *texture = nullptr;
    gltfx_texture_paint paint{};
    glintfx::gltfx_rect_world where{};
    gltfx_draw_2d_refusal expected = gltfx_draw_2d_refusal::none;
};

struct quad_case {
    const glintfx::texture_2d_impl *texture = nullptr;
    gltfx_texture_paint paint{};
    glintfx::gltfx_quad_world corners{};
    gltfx_draw_2d_refusal expected = gltfx_draw_2d_refusal::none;
};

// A region of a 2 x 2 texture that reaches past it.
glintfx::gltfx_rect_texel outside() { return glintfx::gltfx_rect_texel{{1.0, 1.0}, {2.0, 2.0}}; }

gltfx_texture_mirror unknown_mirror() {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    return static_cast<gltfx_texture_mirror>(9);
}

// D-W8-472 for draw_texture(): the values, the texture (not open, another renderer's, a source
// outside it), then the pixel range; each pair of neighbours crossed.
std::array<rect_case, 10> rect_cases(const glintfx::texture_2d_impl *mine,
                                     const glintfx::texture_2d_impl *theirs) {
    using enum gltfx_draw_2d_refusal;
    const double inf = std::numeric_limits<double>::infinity();
    return {{
        {nullptr, paint_of(whole()), rect(k_nan, 0, 1, 1), not_a_number},
        {nullptr, paint_of(whole()), rect(0, 0, 1, inf), infinite},
        {nullptr, paint_of(glintfx::gltfx_rect_texel{{0.0, 0.0}, {-1.0, 1.0}}), rect(0, 0, 1, 1),
         negative_size},
        {nullptr, paint_of(whole(), unknown_mirror()), rect(0, 0, 1, 1), unknown_option},
        {nullptr, paint_of(outside()), rect(k_far, 0, 1, 1), texture_not_open},
        {theirs, paint_of(outside()), rect(k_far, 0, 1, 1), texture_other_renderer},
        {mine, paint_of(outside()), rect(k_far, 0, 1, 1), region_out_of_range},
        {mine, paint_of(whole()), rect(k_far, 0, 1, 1), pixel_position_out_of_range},
        {mine, paint_of(whole(), unknown_mirror()), rect(k_far, 0, 1, 1), unknown_option},
        {mine, paint_of(whole()), rect(0, 0, 1, 1), none},
    }};
}

// D-W8-472 for draw_texture_quad(): the values, the texture, degenerate_quad, the pixel range. The
// rows 6 and 7 (T4b-B1-fix1, D-W8-502, I-2 of the review) cross the shape with the region and with
// the owner: a source outside the texture, or a texture of another renderer, comes BEFORE the
// shape, whatever the shape is.
std::array<quad_case, 9> quad_cases(const glintfx::texture_2d_impl *mine,
                                    const glintfx::texture_2d_impl *theirs) {
    using enum gltfx_draw_2d_refusal;
    const glintfx::gltfx_quad_world far_trapezoid{
        {k_far, 0.0}, {4.0 * k_far, 0.0}, {3.0 * k_far, 2.0}, {2.0 * k_far, 2.0}};
    const glintfx::gltfx_quad_world nan_corner{{k_nan, 0.0}, {4.0, 0.0}, {3.0, 2.0}, {1.0, 2.0}};
    return {{
        {nullptr, paint_of(whole()), nan_corner, not_a_number},
        {mine, paint_of(glintfx::gltfx_rect_texel{{0.0, 0.0}, {1.0, -1.0}}), trapezoid(),
         negative_size},
        {nullptr, paint_of(whole()), collinear(1.0), texture_not_open},
        {mine, paint_of(whole()), collinear(1.0), degenerate_quad},
        {mine, paint_of(whole()), collinear(k_far), degenerate_quad},
        {mine, paint_of(outside()), collinear(1.0), region_out_of_range},
        {theirs, paint_of(whole()), collinear(1.0), texture_other_renderer},
        {mine, paint_of(whole()), far_trapezoid, pixel_position_out_of_range},
        {mine, paint_of(whole()), trapezoid(), none},
    }};
}

// How many rows give their reason, each alone in a frame.
template <typename Case, std::size_t N, typename Draw>
int rows_right(renderer_2d_impl *renderer, const std::array<Case, N> &rows, const Draw &draw) {
    int right = 0;
    for (const Case &row : rows) {
        right += reason_of_one(renderer, [&] { draw(row); }) == row.expected ? 1 : 0;
    }
    return right;
}

// Two renderers with a texture each: `mine` belongs to the first, `theirs` to the second.
struct two_owners {
    renderer_2d_impl *renderer = nullptr;
    renderer_2d_impl *other = nullptr;
    glintfx::texture_2d_impl *mine = nullptr;
    glintfx::texture_2d_impl *theirs = nullptr;
};

two_owners open_two_owners() {
    two_owners owners;
    owners.renderer = make_with_textures();
    owners.other = make_with_textures();
    owners.mine = texture_of(owners.renderer, 77U);
    owners.theirs = texture_of(owners.other, 88U);
    return owners;
}

void close_two_owners(const two_owners &owners) {
    glintfx::draw2d::release_texture_object(owners.theirs);
    glintfx::draw2d::release_texture_object(owners.mine);
    renderer_2d_impl::destroy(owners.other);
    renderer_2d_impl::destroy(owners.renderer);
}

} // namespace

// D-W8-472: a textured rectangle is refused for the FIRST reason, in the order of rect_cases().
GLINTFX_TEST(renderer_2d_impl_a_textured_rect_is_refused_for_the_first_reason_in_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    GLINTFX_CHECK_EQ(rows_right(renderer, rect_cases(owners.mine, owners.theirs),
                                [&](const rect_case &row) {
                                    renderer->draw_texture(row.texture, row.paint, row.where,
                                                           k_layer_0);
                                }),
                     10);
    GLINTFX_CHECK(card.draw_counts.size() == 1); // only the one row that was drawn
    close_two_owners(owners);
}

namespace {

// R2D-TEXTURE T6-B2: one call of the frame machine's draw_atlas_image(), the atlas already read by
// the facade (renderer_2d_facade_atlas.cpp), and the reason it must give.
struct atlas_case {
    glintfx::draw2d::atlas_image_call call{};
    glintfx::gltfx_rect_world where{};
    gltfx_draw_2d_refusal expected = gltfx_draw_2d_refusal::none;
};

// The order of renderer_2d.hpp, each pair of neighbours crossed: each row has the next reason in
// it too, so a swap of two checks gives the wrong answer in that row. The last row has only the
// first reason, with the rest clean.
std::array<atlas_case, 12> atlas_cases(const glintfx::texture_2d_impl *mine,
                                       const glintfx::texture_2d_impl *theirs) {
    using enum gltfx_draw_2d_refusal;
    const double inf = std::numeric_limits<double>::infinity();
    const gltfx_texture_paint fine = paint_of(whole());
    const gltfx_texture_paint unknown = paint_of(whole(), unknown_mirror());
    const gltfx_texture_paint nan_tint =
        paint_of(whole(), gltfx_texture_mirror::none, gltfx_rgba{1.0F, k_float_nan, 1.0F, 1.0F});
    const gltfx_texture_paint inf_tint =
        paint_of(whole(), gltfx_texture_mirror::none, gltfx_rgba{1.0F, 1.0F, k_float_inf, 1.0F});
    return {{
        {{nullptr, fine, stale_region}, rect(k_nan, 0, 1, inf), not_a_number},
        {{nullptr, nan_tint, stale_region}, rect(0, 0, 1, inf), not_a_number},
        {{nullptr, fine, stale_region}, rect(0, 0, -1, inf), infinite},
        {{nullptr, inf_tint, stale_region}, rect(0, 0, -1, 1), infinite},
        {{nullptr, unknown, stale_region}, rect(0, 0, -1, 1), negative_size},
        {{nullptr, unknown, stale_region}, rect(k_far, 0, 1, 1), unknown_option},
        {{nullptr, fine, region_other_atlas}, rect(k_far, 0, 1, 1), texture_not_open},
        {{theirs, fine, region_other_atlas}, rect(k_far, 0, 1, 1), texture_other_renderer},
        {{mine, fine, region_other_atlas}, rect(k_far, 0, 1, 1), region_other_atlas},
        {{mine, fine, stale_region}, rect(k_far, 0, 1, 1), stale_region},
        {{mine, fine, none}, rect(k_far, 0, 1, 1), pixel_position_out_of_range},
        {{mine, unknown, none}, rect(0, 0, 1, 1), unknown_option},
    }};
}

// The bytes a textured rectangle sends, with `submit` drawing it alone in a frame.
template <typename Submit>
std::vector<unsigned char> bytes_of_one(renderer_2d_impl *renderer, const Submit &submit) {
    card.vertex_bytes.clear(); // what a frame that sends nothing leaves here is not this call's
    renderer->begin_frame(gltfx_frame_2d_desc{});
    submit();
    static_cast<void>(renderer->finish_frame());
    return card.vertex_bytes;
}

// The report of the frame that ends now; all zero when the frame ended in an error, which no row
// of the cases below expects.
glintfx::gltfx_frame_2d_report report_of_frame(renderer_2d_impl *renderer) {
    const auto finished = renderer->finish_frame();
    return finished.has_value() ? finished.value() : glintfx::gltfx_frame_2d_report{};
}

// What draw_atlas_image() sends for `paint`, and whether draw_texture() sends exactly that.
struct bytes_compared {
    std::vector<unsigned char> sent;
    bool same = false;
};

bytes_compared compare_with_draw_texture(const two_owners &owners,
                                         const gltfx_texture_paint &paint) {
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::gltfx_rect_world where = rect(10, 20, 30, 40);
    const auto textured = bytes_of_one(
        renderer, [&] { renderer->draw_texture(owners.mine, paint, where, k_layer_0); });
    auto by_receipt = bytes_of_one(renderer, [&] {
        renderer->draw_atlas_image({owners.mine, paint, gltfx_draw_2d_refusal::none}, where,
                                   k_layer_0);
    });
    const bool same = !textured.empty() && textured == by_receipt;
    return bytes_compared{std::move(by_receipt), same};
}

} // namespace

// T6-B2: an image of an atlas is refused for the FIRST reason, in the order of atlas_cases().
GLINTFX_TEST(renderer_2d_impl_an_atlas_image_is_refused_for_the_first_reason_in_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    GLINTFX_CHECK_EQ(rows_right(renderer, atlas_cases(owners.mine, owners.theirs),
                                [&](const atlas_case &row) {
                                    renderer->draw_atlas_image(row.call, row.where, k_layer_0);
                                }),
                     12);
    GLINTFX_CHECK(card.draw_counts.empty()); // every row is refused, none of them drawn
    close_two_owners(owners);
}

// T6-B2: what reaches the card is what draw_texture() sends for the same region, mirror, tint and
// rectangle, byte for byte. The rows differ from one another, so a machine that dropped the mirror,
// the tint or the region would show here.
GLINTFX_TEST(renderer_2d_impl_an_atlas_image_reaches_the_card_as_draw_texture_does) {
    reset();
    const two_owners owners = open_two_owners();
    const glintfx::gltfx_rect_texel half{{1.0, 0.0}, {1.0, 2.0}};
    const std::array<gltfx_texture_paint, 5> paints{
        paint_of(half),
        paint_of(half, gltfx_texture_mirror::flip_left_right),
        paint_of(half, gltfx_texture_mirror::flip_top_bottom),
        paint_of(half, gltfx_texture_mirror::flip_left_right_and_top_bottom),
        paint_of(half, gltfx_texture_mirror::none, gltfx_rgba{0.5F, 0.25F, 0.125F, 0.75F}),
    };
    int same = 0;
    int differ_from_the_first = 0;
    std::vector<unsigned char> first;
    for (const gltfx_texture_paint &paint : paints) {
        const bytes_compared compared = compare_with_draw_texture(owners, paint);
        same += compared.same ? 1 : 0;
        differ_from_the_first += (!first.empty() && compared.sent != first) ? 1 : 0;
        if (first.empty()) {
            first = compared.sent;
        }
    }
    GLINTFX_CHECK_EQ(same, 5);
    GLINTFX_CHECK_EQ(differ_from_the_first, 4);
    close_two_owners(owners);
}

// T6-B2: each reason of the receipt has its own counter in the report, the ends of the pieces add
// up, and nothing is sent for a refused one.
GLINTFX_TEST(renderer_2d_impl_an_atlas_receipt_reason_counts_in_its_own_counter) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const gltfx_texture_paint fine = paint_of(whole());
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_image({owners.mine, fine, gltfx_draw_2d_refusal::stale_region},
                               rect(0, 0, 1, 1), k_layer_0);
    renderer->draw_atlas_image({owners.mine, fine, gltfx_draw_2d_refusal::region_other_atlas},
                               rect(0, 0, 1, 1), k_layer_0);
    renderer->draw_atlas_image({owners.mine, fine, gltfx_draw_2d_refusal::region_other_atlas},
                               rect(0, 0, 1, 1), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{3});
    GLINTFX_CHECK_EQ(report.pieces_refused_stale_region, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_region_other_atlas, std::uint64_t{2});
    GLINTFX_CHECK(report.first_refusal == gltfx_draw_2d_refusal::stale_region);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(ends_add_up(report));
    GLINTFX_CHECK(card.draw_counts.empty());
    close_two_owners(owners);
}

// T6-B2: with no frame open a call is dropped and counted outside the frame, whatever its receipt
// says, never as refused.
GLINTFX_TEST(renderer_2d_impl_an_atlas_image_with_no_frame_open_is_counted_outside_it) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->draw_atlas_image(
        {owners.mine, paint_of(whole()), gltfx_draw_2d_refusal::stale_region}, rect(0, 0, 1, 1),
        k_layer_0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_dropped_outside_frame, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_submitted, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{0});
    close_two_owners(owners);
}

// T6-B2: the layer reaches the piece (the one of the lower layer is sent first, whichever came
// first), and two images of one texture, one after the other, are one draw call and one switch.
GLINTFX_TEST(renderer_2d_impl_atlas_images_keep_their_layer_and_share_a_draw_call) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::draw2d::atlas_image_call call{owners.mine, paint_of(whole()),
                                                 gltfx_draw_2d_refusal::none};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_image(call, rect(100, 0, 1, 1), glintfx::gltfx_draw_layer{5});
    renderer->draw_atlas_image(call, rect(200, 0, 1, 1), glintfx::gltfx_draw_layer{1});
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{2});
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.texture_switches, std::uint64_t{1});
    GLINTFX_CHECK(sent_vertex(0, 0) == 200.0F);
    GLINTFX_CHECK(sent_vertex(4, 0) == 100.0F);
    close_two_owners(owners);
}

namespace {

// R2D-ATLAS-QUAD A2: one call of draw_atlas_quad(), its corners, and the reason it must give.
struct atlas_quad_case {
    glintfx::draw2d::atlas_quad_call call{};
    glintfx::gltfx_quad_world corners{};
    gltfx_draw_2d_refusal expected = gltfx_draw_2d_refusal::none;
};

// A trapezoid past the pixel range the vertex program can scale, with the shape quad_cases() uses.
glintfx::gltfx_quad_world far_quad() {
    return glintfx::gltfx_quad_world{
        {k_far, 0.0}, {4.0 * k_far, 0.0}, {3.0 * k_far, 2.0}, {2.0 * k_far, 2.0}};
}

// The trapezoid with a NaN in its first corner, and with an infinity in it.
glintfx::gltfx_quad_world nan_corner_quad() {
    return glintfx::gltfx_quad_world{{k_nan, 0.0}, {4.0, 0.0}, {3.0, 2.0}, {1.0, 2.0}};
}
glintfx::gltfx_quad_world inf_corner_quad() {
    return glintfx::gltfx_quad_world{
        {0.0, 0.0}, {4.0, 0.0}, {3.0, 2.0}, {std::numeric_limits<double>::infinity(), 2.0}};
}

// The order of draw_atlas_quad(), each pair of neighbours crossed: each row holds the next reason
// too, so swapping two checks gives the wrong answer in that row.
std::array<atlas_quad_case, 13> atlas_quad_cases(const glintfx::texture_2d_impl *mine,
                                                 const glintfx::texture_2d_impl *theirs) {
    using enum gltfx_draw_2d_refusal;
    const gltfx_texture_paint fine = paint_of(whole());
    const gltfx_texture_paint unknown = paint_of(whole(), unknown_mirror());
    const gltfx_texture_paint nan_tint =
        paint_of(whole(), gltfx_texture_mirror::none, gltfx_rgba{1.0F, k_float_nan, 1.0F, 1.0F});
    const gltfx_texture_paint inf_tint =
        paint_of(whole(), gltfx_texture_mirror::none, gltfx_rgba{1.0F, 1.0F, k_float_inf, 1.0F});
    return {{
        {{nullptr, fine, stale_region}, nan_corner_quad(), not_a_number},
        {{nullptr, fine, stale_region}, inf_corner_quad(), infinite},
        {{nullptr, nan_tint, stale_region}, trapezoid(), not_a_number},
        {{nullptr, inf_tint, stale_region}, trapezoid(), infinite},
        {{nullptr, unknown, stale_region}, trapezoid(), unknown_option},
        {{nullptr, fine, region_other_atlas}, trapezoid(), texture_not_open},
        {{theirs, fine, region_other_atlas}, trapezoid(), texture_other_renderer},
        {{mine, fine, region_other_atlas}, trapezoid(), region_other_atlas},
        {{mine, fine, stale_region}, collinear(1.0), stale_region},
        {{mine, fine, none}, collinear(1.0), degenerate_quad},
        {{mine, fine, none}, far_quad(), pixel_position_out_of_range},
        {{mine, unknown, none}, trapezoid(), unknown_option},
        {{mine, fine, none}, trapezoid(), none},
    }};
}

// The bytes draw_texture_quad() sends and the bytes draw_atlas_quad() sends for the same paint.
bytes_compared compare_quad_with_draw_texture_quad(const two_owners &owners,
                                                   const gltfx_texture_paint &paint) {
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::gltfx_quad_world corners = trapezoid();
    const auto textured = bytes_of_one(
        renderer, [&] { renderer->draw_texture_quad(owners.mine, paint, corners, k_layer_0); });
    auto by_receipt = bytes_of_one(renderer, [&] {
        renderer->draw_atlas_quad({owners.mine, paint, gltfx_draw_2d_refusal::none}, corners,
                                  k_layer_0);
    });
    const bool same = !textured.empty() && textured == by_receipt;
    return bytes_compared{std::move(by_receipt), same};
}

// The trapezoid of trapezoid() moved right by `dx`, so two pieces of a frame are told apart.
glintfx::gltfx_quad_world moved_trapezoid(double dx) {
    return glintfx::gltfx_quad_world{{dx, 0.0}, {4.0 + dx, 0.0}, {3.0 + dx, 2.0}, {1.0 + dx, 2.0}};
}

} // namespace

// A2 Q4: a quad of an atlas is refused for the FIRST reason, in the order of atlas_quad_cases().
GLINTFX_TEST(renderer_2d_impl_an_atlas_quad_is_refused_for_the_first_reason_in_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    int right = 0;
    int index = 0;
    for (const atlas_quad_case &row : atlas_quad_cases(owners.mine, owners.theirs)) {
        const gltfx_draw_2d_refusal got = reason_of_one(
            renderer, [&] { renderer->draw_atlas_quad(row.call, row.corners, k_layer_0); });
        right += got == row.expected ? 1 : 0;
        if (got != row.expected) {
            std::println("atlas_quad row {} deu {} (quer {})", index,
                         glintfx::gltfx_draw_2d_refusal_name(got),
                         glintfx::gltfx_draw_2d_refusal_name(row.expected));
        }
        ++index;
    }
    GLINTFX_CHECK_EQ(right, 13);
    // Only the last row is a piece that is drawn (its receipt is current); the twelve before it are
    // refused.
    GLINTFX_CHECK_EQ(card.draw_counts.size(), std::size_t{1});
    close_two_owners(owners);
}

// A2 Q1 (a): a stale receipt is refused once, counted once in its own counter, and nothing is sent.
GLINTFX_TEST(renderer_2d_impl_an_atlas_quad_stale_receipt_is_counted_once_and_paints_nothing) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_quad({owners.mine, paint_of(whole()), gltfx_draw_2d_refusal::stale_region},
                              trapezoid(), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_stale_region, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(ends_add_up(report));
    GLINTFX_CHECK(card.draw_counts.empty());
    close_two_owners(owners);
}

// A2 Q1 (b): a receipt of another atlas is refused once, counted once, and nothing is sent.
GLINTFX_TEST(
    renderer_2d_impl_an_atlas_quad_other_atlas_receipt_is_counted_once_and_paints_nothing) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_quad(
        {owners.mine, paint_of(whole()), gltfx_draw_2d_refusal::region_other_atlas}, trapezoid(),
        k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_region_other_atlas, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(card.draw_counts.empty());
    close_two_owners(owners);
}

// A2 Q1 (c2): the call the facade writes for a moved-from atlas (null texture, texture_not_open) is
// refused once, counted once, and sends no vertex. The same value is proved from the facade by
// renderer_2d_facade_atlas_test.
GLINTFX_TEST(renderer_2d_impl_an_atlas_quad_of_a_moved_atlas_is_counted_once_and_paints_nothing) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_quad({nullptr, paint_of(whole()), gltfx_draw_2d_refusal::texture_not_open},
                              trapezoid(), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_texture_not_open, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(card.draw_counts.empty());
    close_two_owners(owners);
}

// A2 Q2: what reaches the card is what draw_texture_quad() sends for the same region, mirror and
// tint, byte for byte. The region starts at x = 1, not at the origin of the texture.
GLINTFX_TEST(renderer_2d_impl_an_atlas_quad_reaches_the_card_as_draw_texture_quad_does) {
    reset();
    const two_owners owners = open_two_owners();
    const glintfx::gltfx_rect_texel half{{1.0, 0.0}, {1.0, 2.0}};
    const std::array<gltfx_texture_paint, 5> paints{
        paint_of(half),
        paint_of(half, gltfx_texture_mirror::flip_left_right),
        paint_of(half, gltfx_texture_mirror::flip_top_bottom),
        paint_of(half, gltfx_texture_mirror::flip_left_right_and_top_bottom),
        paint_of(half, gltfx_texture_mirror::none, gltfx_rgba{0.5F, 0.25F, 0.125F, 0.75F}),
    };
    int same = 0;
    int differ_from_the_first = 0;
    std::vector<unsigned char> first;
    for (const gltfx_texture_paint &paint : paints) {
        const bytes_compared compared = compare_quad_with_draw_texture_quad(owners, paint);
        same += compared.same ? 1 : 0;
        differ_from_the_first += (!first.empty() && compared.sent != first) ? 1 : 0;
        if (first.empty()) {
            first = compared.sent;
        }
    }
    GLINTFX_CHECK_EQ(same, 5);
    GLINTFX_CHECK_EQ(differ_from_the_first, 4);
    close_two_owners(owners);
}

// A2 Q3: the degenerate quad is refused as degenerate_quad with a current receipt, and as stale
// with a stale one: the receipt speaks first.
GLINTFX_TEST(renderer_2d_impl_an_atlas_quad_degenerate_comes_after_the_receipt) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const gltfx_texture_paint fine = paint_of(whole());
    GLINTFX_CHECK(reason_of_one(renderer, [&] {
                      renderer->draw_atlas_quad(
                          {owners.mine, fine, gltfx_draw_2d_refusal::stale_region}, collinear(1.0),
                          k_layer_0);
                  }) == gltfx_draw_2d_refusal::stale_region);
    GLINTFX_CHECK(reason_of_one(renderer, [&] {
                      renderer->draw_atlas_quad({owners.mine, fine, gltfx_draw_2d_refusal::none},
                                                collinear(1.0), k_layer_0);
                  }) == gltfx_draw_2d_refusal::degenerate_quad);
    close_two_owners(owners);
}

// A2 Q5: the receipt is read at the call. A caller that changes its own call after the call leaves
// the piece as it was sent: the frame sends the piece with the bytes of draw_texture_quad().
GLINTFX_TEST(renderer_2d_impl_an_atlas_quad_is_sent_as_read_at_the_call) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const gltfx_texture_paint paint = paint_of(whole());
    const auto textured = bytes_of_one(
        renderer, [&] { renderer->draw_texture_quad(owners.mine, paint, trapezoid(), k_layer_0); });
    glintfx::draw2d::atlas_quad_call call{owners.mine, paint, gltfx_draw_2d_refusal::none};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_quad(call, trapezoid(), k_layer_0);
    call.receipt = gltfx_draw_2d_refusal::stale_region; // changed after the call, not read again
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK(card.vertex_bytes == textured);
    close_two_owners(owners);
}

// A2 Q6 (inference until this test is green): an image and a quad of one atlas, one after the
// other, are one draw call and one texture switch.
GLINTFX_TEST(renderer_2d_impl_an_atlas_image_and_quad_share_a_draw_call) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_image({owners.mine, paint_of(whole()), gltfx_draw_2d_refusal::none},
                               rect(100, 0, 1, 1), k_layer_0);
    renderer->draw_atlas_quad({owners.mine, paint_of(whole()), gltfx_draw_2d_refusal::none},
                              moved_trapezoid(200.0), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{2});
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.texture_switches, std::uint64_t{1});
    close_two_owners(owners);
}

// A2 QL: the quad reaches its layer, and the lower layer is sent first whichever came first.
GLINTFX_TEST(renderer_2d_impl_atlas_quads_keep_their_layer) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::draw2d::atlas_quad_call call{owners.mine, paint_of(whole()),
                                                gltfx_draw_2d_refusal::none};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_quad(call, moved_trapezoid(100.0), glintfx::gltfx_draw_layer{5});
    renderer->draw_atlas_quad(call, moved_trapezoid(200.0), glintfx::gltfx_draw_layer{1});
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{2});
    GLINTFX_CHECK(sent_vertex(0, 0) == 200.0F);
    GLINTFX_CHECK(sent_vertex(4, 0) == 100.0F);
    close_two_owners(owners);
}

namespace {

using glintfx::gltfx_rgba;
using glintfx::gltfx_textured_vertex_2d;
using glintfx::gltfx_vec2_world;

// A3: the image of an atlas in these tests is ONE texel, in the cell at (1, 1) of the 2 by 2
// texture of texture_of(): its origin is not 0, and its size is the origin of the far edge.
glintfx::gltfx_rect_texel cell_at_one() {
    return glintfx::gltfx_rect_texel{{1.0, 1.0}, {1.0, 1.0}};
}

// A textured vertex: a position in world pixels, a white tint, and a texel of the image.
gltfx_textured_vertex_2d textured_corner(double x, double y, double u, double v) {
    return gltfx_textured_vertex_2d{glintfx::gltfx_vec2_world{x, y},
                                    gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F},
                                    glintfx::gltfx_vec2_texel{u, v}};
}

// One triangle, in pixels from x0 to x0 + 10 and 10 down, with `first` as its first texel and the
// centre of the image as the other two.
std::array<gltfx_textured_vertex_2d, 3> triangle_at(double x0, glintfx::gltfx_vec2_texel first) {
    return {textured_corner(x0, 0.0, first.x, first.y), textured_corner(x0 + 10.0, 0.0, 0.5, 0.5),
            textured_corner(x0, 10.0, 0.5, 0.5)};
}

// The call of fill_atlas_triangles() with the image of cell_at_one(), read as current by default.
glintfx::draw2d::atlas_triangles_call
plain_call(const glintfx::texture_2d_impl *texture,
           std::span<const gltfx_textured_vertex_2d> vertices,
           gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none) {
    return glintfx::draw2d::atlas_triangles_call{texture,  receipt, cell_at_one(),
                                                 vertices, {},      false};
}

// The same triangles moved into the cell: each texel plus the cell's corner (1, 1).
std::array<gltfx_textured_vertex_2d, 3> moved_by_cell(std::array<gltfx_textured_vertex_2d, 3> in) {
    for (gltfx_textured_vertex_2d &vertex : in) {
        vertex.texel.x += 1.0;
        vertex.texel.y += 1.0;
    }
    return in;
}

// The report of one call made in its own frame, whatever it sent.
template <typename Call>
glintfx::gltfx_frame_2d_report report_of_call(renderer_2d_impl *renderer, const Call &call) {
    renderer->begin_frame(gltfx_frame_2d_desc{});
    call();
    return report_of_frame(renderer);
}

// One row of the order of draw_atlas_triangles(): the call, and the reason it must give.
struct triangles_row {
    const glintfx::texture_2d_impl *texture = nullptr;
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
    std::vector<gltfx_textured_vertex_2d> vertices;
    std::vector<std::uint32_t> indices;
    bool indexed = false;
    glintfx::gltfx_rect_texel source = cell_at_one();
    gltfx_draw_2d_refusal expected = gltfx_draw_2d_refusal::none;
};

// The rows of the order of draw_atlas_triangles(), each pair of neighbours crossed: each row holds
// the reason of the next step too, so swapping two checks gives the wrong answer in that row.
std::vector<triangles_row> order_rows(const two_owners &owners) {
    using enum gltfx_draw_2d_refusal;
    const double past_right = std::nextafter(1.0, 2.0);
    const auto four = [] {
        std::vector<gltfx_textured_vertex_2d> list;
        for (const gltfx_textured_vertex_2d &vertex : triangle_at(10.0, {0.5, 0.5})) {
            list.push_back(vertex);
        }
        list.push_back(textured_corner(10.0, 20.0, 0.5, 0.5));
        return list;
    };
    const auto three = [](glintfx::gltfx_vec2_texel first) {
        const auto list = triangle_at(10.0, first);
        return std::vector<gltfx_textured_vertex_2d>(list.begin(), list.end());
    };
    const auto far = [] {
        const auto list = triangle_at(k_far, {0.5, 0.5});
        return std::vector<gltfx_textured_vertex_2d>(list.begin(), list.end());
    };
    const auto far_past = [](double texel_x) {
        const auto list = triangle_at(k_far, {texel_x, 0.5});
        return std::vector<gltfx_textured_vertex_2d>(list.begin(), list.end());
    };
    const glintfx::gltfx_vec2_texel nan_texel{k_nan, 0.5};
    const glintfx::gltfx_vec2_texel inf_texel{0.5, std::numeric_limits<double>::infinity()};
    std::vector<triangles_row> rows;
    rows.push_back(
        {owners.mine, stale_region, four(), {}, false, cell_at_one(), count_not_multiple_of_three});
    rows.push_back(
        {owners.mine, stale_region, three(nan_texel), {}, false, cell_at_one(), not_a_number});
    rows.push_back(
        {owners.mine, stale_region, three(inf_texel), {}, false, cell_at_one(), infinite});
    rows.push_back(
        {nullptr, region_other_atlas, three(nan_texel), {}, false, cell_at_one(), not_a_number});
    rows.push_back({nullptr,
                    region_other_atlas,
                    three({0.5, 0.5}),
                    {},
                    false,
                    cell_at_one(),
                    texture_not_open});
    rows.push_back({owners.theirs,
                    region_other_atlas,
                    three({0.5, 0.5}),
                    {},
                    false,
                    cell_at_one(),
                    texture_other_renderer});
    rows.push_back({owners.mine,
                    region_other_atlas,
                    three({0.5, 0.5}),
                    {},
                    false,
                    cell_at_one(),
                    region_other_atlas});
    rows.push_back(
        {owners.mine, stale_region, three({0.5, 0.5}), {}, false, cell_at_one(), stale_region});
    rows.push_back({owners.mine,
                    none,
                    three({past_right, 0.5}),
                    {},
                    false,
                    cell_at_one(),
                    region_out_of_range});
    rows.push_back(
        {owners.mine, none, far(), {}, false, cell_at_one(), pixel_position_out_of_range});
    rows.push_back(
        {owners.mine, none, far_past(past_right), {}, false, cell_at_one(), region_out_of_range});
    rows.push_back({owners.mine, none, three({0.5, 0.5}), {}, false, cell_at_one(), none});
    rows.push_back({owners.mine,
                    stale_region,
                    three({0.5, 0.5}),
                    {0U, 1U, 5U},
                    true,
                    cell_at_one(),
                    index_out_of_range});
    return rows;
}

} // namespace

// A3 T1: the four corners of the image are accepted; one ulp past each edge, and a NaN or an
// infinity in a texel, are refused. The cell is not at the origin, so the sum is what tells them.
GLINTFX_TEST(renderer_2d_impl_atlas_triangles_texels_are_checked_in_the_image_edges) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const std::array<glintfx::gltfx_vec2_texel, 4> corners{
        {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {1.0, 1.0}}};
    for (const glintfx::gltfx_vec2_texel &corner : corners) {
        const auto list = triangle_at(10.0, corner);
        GLINTFX_CHECK(reason_of_one(renderer, [&] {
                          renderer->draw_atlas_triangles(plain_call(owners.mine, list), k_layer_0);
                      }) == gltfx_draw_2d_refusal::none);
    }
    const double past_right = std::nextafter(1.0, 2.0);
    const double before_left = std::nextafter(0.0, -1.0);
    const std::array<glintfx::gltfx_vec2_texel, 4> outside{
        {{past_right, 0.5}, {before_left, 0.5}, {0.5, past_right}, {0.5, before_left}}};
    for (const glintfx::gltfx_vec2_texel &texel : outside) {
        const auto list = triangle_at(10.0, texel);
        GLINTFX_CHECK(reason_of_one(renderer, [&] {
                          renderer->draw_atlas_triangles(plain_call(owners.mine, list), k_layer_0);
                      }) == gltfx_draw_2d_refusal::region_out_of_range);
    }
    const auto nan_list = triangle_at(10.0, {k_nan, 0.5});
    GLINTFX_CHECK(reason_of_one(renderer, [&] {
                      renderer->draw_atlas_triangles(plain_call(owners.mine, nan_list), k_layer_0);
                  }) == gltfx_draw_2d_refusal::not_a_number);
    const auto inf_list = triangle_at(10.0, {0.5, std::numeric_limits<double>::infinity()});
    GLINTFX_CHECK(reason_of_one(renderer, [&] {
                      renderer->draw_atlas_triangles(plain_call(owners.mine, inf_list), k_layer_0);
                  }) == gltfx_draw_2d_refusal::infinite);
    close_two_owners(owners);
}

// A3 T2: the vertices sent are those fill_textured_triangles() sends for the atlas texture with
// the texels moved into the cell, byte for byte, plain and indexed.
GLINTFX_TEST(renderer_2d_impl_fill_atlas_triangles_sends_what_textured_triangles_send_moved) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const auto list = triangle_at(10.0, {0.25, 0.5});
    const auto moved = moved_by_cell(list);
    const auto expected = bytes_of_one(
        renderer, [&] { renderer->fill_textured_triangles(owners.mine, moved, k_layer_0); });
    const auto actual = bytes_of_one(renderer, [&] {
        renderer->draw_atlas_triangles(plain_call(owners.mine, list), k_layer_0);
    });
    GLINTFX_CHECK(!expected.empty());
    GLINTFX_CHECK(actual == expected);
    const std::array<std::uint32_t, 3> indices{2U, 0U, 1U};
    const auto expected_indexed = bytes_of_one(renderer, [&] {
        renderer->fill_indexed_textured_triangles(owners.mine, moved, indices, k_layer_0);
    });
    glintfx::draw2d::atlas_triangles_call indexed = plain_call(owners.mine, list);
    indexed.indices = indices;
    indexed.indexed = true;
    const auto actual_indexed =
        bytes_of_one(renderer, [&] { renderer->draw_atlas_triangles(indexed, k_layer_0); });
    GLINTFX_CHECK(!expected_indexed.empty());
    GLINTFX_CHECK(actual_indexed == expected_indexed);
    close_two_owners(owners);
}

// A3 T7: texels in reverse order on each axis give the vertices of fill_textured_triangles() in
// the same order, inside the enumeration of T2.
GLINTFX_TEST(renderer_2d_impl_atlas_triangles_mirrored_texels_send_the_mirrored_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const auto list = triangle_at(10.0, {0.75, 0.75});
    const auto moved = moved_by_cell(list);
    const auto expected = bytes_of_one(
        renderer, [&] { renderer->fill_textured_triangles(owners.mine, moved, k_layer_0); });
    const auto actual = bytes_of_one(renderer, [&] {
        renderer->draw_atlas_triangles(plain_call(owners.mine, list), k_layer_0);
    });
    GLINTFX_CHECK(!expected.empty());
    GLINTFX_CHECK(actual == expected);
    close_two_owners(owners);
}

// Whether a float -0.0 is one of the 4-byte words of `bytes` (the texels are floats in the stream).
static bool has_negative_zero(const std::vector<unsigned char> &bytes) {
    const float minus_zero = -0.0F;
    unsigned char pattern[sizeof(float)]{};
    std::memcpy(pattern, &minus_zero, sizeof(float));
    for (std::size_t at = 0; at + sizeof(float) <= bytes.size(); at += sizeof(float)) {
        if (std::memcmp(bytes.data() + at, pattern, sizeof(float)) == 0) {
            return true;
        }
    }
    return false;
}

// A3 guard of the overload (CTO, Emenda 1, 18:39): fill_textured_triangles() keeps the sign of a
// negative-zero texel. The old path must not add a zero origin, because -0.0 + 0.0 is +0.0.
GLINTFX_TEST(renderer_2d_impl_fill_textured_triangles_keeps_the_sign_of_a_negative_zero_texel) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const auto list = triangle_at(10.0, {-0.0, 0.5});
    card.vertex_bytes.clear(); // what the frame before sent is not what this one sends
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_textured_triangles(owners.mine, list, k_layer_0);
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK(has_negative_zero(card.vertex_bytes));
    close_two_owners(owners);
}

// A3 T3: the receipt is read at the call: one that is stale at the call is refused, and the
// current one is drawn.
GLINTFX_TEST(renderer_2d_impl_atlas_triangles_refuses_a_receipt_stale_at_the_call) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const auto list = triangle_at(10.0, {0.5, 0.5});
    GLINTFX_CHECK(reason_of_one(renderer, [&] {
                      renderer->draw_atlas_triangles(
                          plain_call(owners.mine, list, gltfx_draw_2d_refusal::stale_region),
                          k_layer_0);
                  }) == gltfx_draw_2d_refusal::stale_region);
    GLINTFX_CHECK(reason_of_one(renderer, [&] {
                      renderer->draw_atlas_triangles(plain_call(owners.mine, list), k_layer_0);
                  }) == gltfx_draw_2d_refusal::none);
    card.draw_counts.clear();
    close_two_owners(owners);
}

// A3 T4 (R11), plain: the list is overwritten right after the call, the frame still open; the
// piece sent is the one the call read.
GLINTFX_TEST(renderer_2d_impl_fill_atlas_triangles_reads_its_list_only_during_the_call) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    auto list = triangle_at(10.0, {0.25, 0.5});
    const auto expected = bytes_of_one(renderer, [&] {
        renderer->fill_textured_triangles(owners.mine, moved_by_cell(list), k_layer_0);
    });
    card.vertex_bytes.clear(); // what the frame before sent is not what this one sends
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_triangles(plain_call(owners.mine, list), k_layer_0);
    list = triangle_at(90.0, {0.0, 0.0});
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK(!expected.empty());
    GLINTFX_CHECK(card.vertex_bytes == expected);
    close_two_owners(owners);
}

// A3 T4 (R11), indexed: the same, with the indices and the vertices both overwritten.
GLINTFX_TEST(renderer_2d_impl_fill_indexed_atlas_triangles_reads_lists_only_during_the_call) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    auto list = triangle_at(10.0, {0.25, 0.5});
    std::array<std::uint32_t, 3> indices{2U, 0U, 1U};
    const auto expected = bytes_of_one(renderer, [&] {
        renderer->fill_indexed_textured_triangles(owners.mine, moved_by_cell(list), indices,
                                                  k_layer_0);
    });
    glintfx::draw2d::atlas_triangles_call call = plain_call(owners.mine, list);
    call.indices = indices;
    call.indexed = true;
    card.vertex_bytes.clear(); // what the frame before sent is not what this one sends
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_triangles(call, k_layer_0);
    list = triangle_at(90.0, {0.0, 0.0});
    indices = {0U, 0U, 0U};
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK(!expected.empty());
    GLINTFX_CHECK(card.vertex_bytes == expected);
    close_two_owners(owners);
}

// A3 T5: the order of draw_atlas_triangles() from the second reason on, each pair of neighbours
// crossed (too_many_vertices is not in the order: a count of 2^32 vertices is not a span). The
// number of rows is printed, and none of them, or a wrong one, fails the case.
GLINTFX_TEST(renderer_2d_impl_atlas_triangles_refuse_for_the_first_reason_in_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const std::vector<triangles_row> rows = order_rows(owners);
    std::size_t right = 0;
    std::size_t index = 0;
    for (const triangles_row &row : rows) {
        const std::span<const gltfx_textured_vertex_2d> vertices(row.vertices);
        const std::span<const std::uint32_t> indices(row.indices);
        const glintfx::draw2d::atlas_triangles_call call{row.texture, row.receipt, row.source,
                                                         vertices,    indices,     row.indexed};
        const gltfx_draw_2d_refusal got =
            reason_of_one(renderer, [&] { renderer->draw_atlas_triangles(call, k_layer_0); });
        right += got == row.expected ? 1U : 0U;
        if (got != row.expected) {
            std::println("atlas_triangles row {} deu {} (quer {})", index,
                         glintfx::gltfx_draw_2d_refusal_name(got),
                         glintfx::gltfx_draw_2d_refusal_name(row.expected));
        }
        ++index;
    }
    std::println("atlas_triangles: {} de {} linhas da ordem na razao certa", right, rows.size());
    GLINTFX_CHECK_EQ(rows.size(), std::size_t{13});
    GLINTFX_CHECK_EQ(right, rows.size());
    close_two_owners(owners);
}

// A3 T6: an empty call confers its receipt in the call, and counts a piece refused for the reason
// the receipt gives, as the call with vertices does; the current receipt counts nothing.
GLINTFX_TEST(renderer_2d_impl_an_empty_atlas_triangles_call_checks_its_receipt_only) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const std::span<const gltfx_textured_vertex_2d> none_vertices{};
    const auto stale = report_of_call(renderer, [&] {
        renderer->draw_atlas_triangles(
            plain_call(owners.mine, none_vertices, gltfx_draw_2d_refusal::stale_region), k_layer_0);
    });
    GLINTFX_CHECK_EQ(stale.pieces_refused_stale_region, std::uint64_t{1});
    GLINTFX_CHECK_EQ(stale.pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK(stale.first_refusal == gltfx_draw_2d_refusal::stale_region);
    GLINTFX_CHECK_EQ(stale.draw_calls, std::uint64_t{0});
    const auto moved = report_of_call(renderer, [&] {
        renderer->draw_atlas_triangles(
            plain_call(nullptr, none_vertices, gltfx_draw_2d_refusal::stale_region), k_layer_0);
    });
    GLINTFX_CHECK_EQ(moved.pieces_refused_texture_not_open, std::uint64_t{1});
    GLINTFX_CHECK(moved.first_refusal == gltfx_draw_2d_refusal::texture_not_open);
    const auto other_atlas = report_of_call(renderer, [&] {
        renderer->draw_atlas_triangles(
            plain_call(owners.mine, none_vertices, gltfx_draw_2d_refusal::region_other_atlas),
            k_layer_0);
    });
    GLINTFX_CHECK_EQ(other_atlas.pieces_refused_region_other_atlas, std::uint64_t{1});
    const auto theirs = report_of_call(renderer, [&] {
        renderer->draw_atlas_triangles(
            plain_call(owners.theirs, none_vertices, gltfx_draw_2d_refusal::stale_region),
            k_layer_0);
    });
    GLINTFX_CHECK_EQ(theirs.pieces_refused_stale_region, std::uint64_t{1});
    GLINTFX_CHECK_EQ(theirs.pieces_refused_texture_other_renderer, std::uint64_t{0});
    const auto current = report_of_call(renderer, [&] {
        renderer->draw_atlas_triangles(plain_call(owners.mine, none_vertices), k_layer_0);
        renderer->draw_atlas_triangles(plain_call(owners.theirs, none_vertices), k_layer_0);
    });
    GLINTFX_CHECK_EQ(current.pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(current.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK_EQ(current.draw_calls, std::uint64_t{0});
    renderer->draw_atlas_triangles(
        plain_call(owners.mine, none_vertices, gltfx_draw_2d_refusal::stale_region), k_layer_0);
    const auto outside = report_of_call(renderer, [] {});
    GLINTFX_CHECK_EQ(outside.pieces_dropped_outside_frame, std::uint64_t{1});
    GLINTFX_CHECK(card.draw_counts.empty());
    close_two_owners(owners);
}

// A3 T8: a piece kept before its texture is released is sent at the end of the frame, with the
// bytes the call read; the release waits for the frame.
GLINTFX_TEST(renderer_2d_impl_atlas_triangles_kept_before_a_release_are_sent_at_the_flush) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 95U);
    const auto list = triangle_at(10.0, {0.25, 0.5});
    const auto expected = bytes_of_one(renderer, [&] {
        renderer->fill_textured_triangles(texture, moved_by_cell(list), k_layer_0);
    });
    card.vertex_bytes.clear(); // what the frame before sent is not what this one sends
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_triangles(plain_call(texture, list), k_layer_0);
    glintfx::draw2d::release_texture_object(texture);
    const auto report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK(card.vertex_bytes == expected);
    renderer_2d_impl::destroy(renderer);
}

// A3 T9: an image and triangles of one atlas, one after the other, are one draw call and one
// texture switch. INFERENCE until this case passes (the phrase leaves the header if it does not).
GLINTFX_TEST(renderer_2d_impl_atlas_triangles_and_an_atlas_image_share_a_draw_call) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::draw2d::atlas_image_call image{owners.mine, paint_of(cell_at_one()),
                                                  gltfx_draw_2d_refusal::none};
    const auto list = triangle_at(10.0, {0.5, 0.5});
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_image(image, rect(100, 0, 1, 1), k_layer_0);
    renderer->draw_atlas_triangles(plain_call(owners.mine, list), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{2});
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.texture_switches, std::uint64_t{1});
    close_two_owners(owners);
}

// A3 TL: the layer reaches the triangles piece: the lower layer is sent first, whichever came
// first.
GLINTFX_TEST(renderer_2d_impl_atlas_triangles_keep_their_layer) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::draw2d::atlas_image_call image{owners.mine, paint_of(cell_at_one()),
                                                  gltfx_draw_2d_refusal::none};
    const auto list = triangle_at(100.0, {0.5, 0.5});
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_triangles(plain_call(owners.mine, list), glintfx::gltfx_draw_layer{5});
    renderer->draw_atlas_image(image, rect(200, 0, 1, 1), glintfx::gltfx_draw_layer{1});
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK(sent_vertex(0, 0) == 200.0F);
    GLINTFX_CHECK(sent_vertex(4, 0) == 100.0F);
    close_two_owners(owners);
}

// Each texture reason has its own counter, and the counters add up to pieces_refused.
GLINTFX_TEST(renderer_2d_impl_each_texture_reason_has_its_own_counter) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(nullptr, paint_of(whole()), rect(0, 0, 1, 1), k_layer_0);
    renderer->draw_texture(owners.theirs, paint_of(whole()), rect(0, 0, 1, 1), k_layer_0);
    renderer->draw_texture(owners.mine, paint_of(outside()), rect(0, 0, 1, 1), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{3});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_texture_not_open, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_texture_other_renderer, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_region_out_of_range, std::uint64_t{1});
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    close_two_owners(owners);
}

// The textured quadrilateral: the values, then the texture, then degenerate_quad (a property of
// the shape), then the pixel range, in the order of quad_cases().
GLINTFX_TEST(renderer_2d_impl_a_textured_quad_is_refused_for_the_first_reason_in_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    GLINTFX_CHECK_EQ(rows_right(renderer, quad_cases(owners.mine, owners.theirs),
                                [&](const quad_case &row) {
                                    renderer->draw_texture_quad(row.texture, row.paint, row.corners,
                                                                k_layer_0);
                                }),
                     9);
    close_two_owners(owners);
}

// D-W8-455, D-W8-470: the projective weight of each corner reaches its vertex, the coordinate
// stored times it; a parallelogram has weight 1 at every corner.
GLINTFX_TEST(renderer_2d_impl_a_textured_quad_carries_the_projective_weight_of_each_corner) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture_quad(texture, paint_of(whole()), trapezoid(), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(sent_near(0, 8, 1.5F) && sent_near(1, 8, 1.5F));
    GLINTFX_CHECK(sent_near(2, 8, 0.75F) && sent_near(3, 8, 0.75F));
    GLINTFX_CHECK(sent_near(0, 2, 0.0F) && sent_near(0, 3, 0.0F));
    GLINTFX_CHECK(sent_near(1, 2, 1.5F) && sent_near(1, 3, 0.0F));
    GLINTFX_CHECK(sent_near(2, 2, 0.75F) && sent_near(2, 3, 0.75F));
    GLINTFX_CHECK(sent_near(3, 2, 0.0F) && sent_near(3, 3, 0.75F));
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture_quad(
        texture, paint_of(whole()),
        glintfx::gltfx_quad_world{{0.0, 0.0}, {4.0, 0.0}, {5.0, 2.0}, {1.0, 2.0}}, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    int weight_one = 0;
    for (std::size_t corner = 0; corner < 4; ++corner) {
        weight_one += sent_near(corner, 8, 1.0F) ? 1 : 0;
    }
    GLINTFX_CHECK_EQ(weight_one, 4);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// With no frame open a textured call is counted outside the frame, whatever it carries.
GLINTFX_TEST(renderer_2d_impl_a_textured_call_with_no_frame_open_is_counted_outside_the_frame) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    renderer->draw_texture(nullptr, paint_of(whole()), rect(0, 0, 1, 1), k_layer_0);
    renderer->draw_texture_quad(nullptr, paint_of(whole()), trapezoid(), k_layer_0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_dropped_outside_frame, std::uint64_t{2});
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{0});
        GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{0});
    }
    renderer_2d_impl::destroy(renderer);
}

// A textured piece is turned into pixels by the batch transform in force when it is submitted.
GLINTFX_TEST(renderer_2d_impl_a_textured_piece_is_placed_by_the_batch_transform) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 100.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 2.0, .y = 2.0},
    });
    renderer->draw_texture(texture, paint_of(whole()), rect(1, 1, 1, 1), k_layer_0);
    renderer->draw_texture_quad(texture, paint_of(whole()), trapezoid(), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(sent_vertex(0, 0) == 102.0F && sent_vertex(0, 1) == 2.0F);
    GLINTFX_CHECK(sent_vertex(5, 0) == 108.0F && sent_vertex(5, 1) == 0.0F); // the trapezoid
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// A textured piece that finds no memory is counted, whole, and is the error of the frame.
GLINTFX_TEST(renderer_2d_impl_a_textured_piece_that_finds_no_memory_is_counted_and_is_the_error) {
    reset();
    deny_growth = false;
    gl_function_table table = fake_table();
    table.glDeleteTextures = &f_delete_textures;
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 1,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    deny_growth = true;
    for (int i = 0; i < 5; ++i) {
        renderer->draw_texture(texture, paint_of(whole()), rect(i, 0, 1, 1), k_layer_0);
    }
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_error() && report.err().code() == gltfx_err_code::out_of_memory);
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_submitted, std::uint64_t{5});
    GLINTFX_CHECK(last.pieces_dropped_out_of_memory > 0 && last.pieces_drawn > 0);
    GLINTFX_CHECK(ends_add_up(last));
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// ---- R2D-SHAPES S5-C1: fill_ellipse() and stroke_ellipse() in the frame machine ----------------
// One call is one piece of the triangles of ellipse_pixels.hpp, refused whole and counted once with
// its reason, in the order of the vocabulary; with no frame open, it is counted outside the frame;
// the curve distance given to create() sets the segments. Expected values from the geometry, not
// read from the code: a circle of radius r pixels with the largest distance e is
// n = ceil(pi / acos(1 - e / r)) equal segments (arc_parameters.hpp, the uniform regime): r = 10,
// e = 0.25 gives 15 (the centre and 15 rim points, 45 indices); e = 1 gives 7 (8 points, 21
// indices); r = 20, e = 0.25 gives 20 (60 indices). The fan starts at the centre, then t = 0, the
// point at +x.
namespace {

constexpr glintfx::gltfx_ellipse_world k_circle{{100.0, 100.0}, 10.0, 10.0, {0.0}};

[[nodiscard]] renderer_2d_impl *make_with_curve_error(double pixels) {
    const gl_function_table table = fake_table();
    renderer_2d_options options{true, 16};
    options.curve_max_error_pixels = pixels;
    auto created = renderer_2d_impl::create(fake_host(), table, options);
    GLINTFX_CHECK(created.has_value());
    return created.has_value() ? created.value() : nullptr;
}

[[nodiscard]] std::size_t sent_vertex_count() {
    return card.vertex_bytes.size() / (k_floats_per_vertex * sizeof(float));
}

[[nodiscard]] glintfx::gltfx_stroke world_stroke(double thickness) {
    return glintfx::gltfx_stroke{thickness, glintfx::gltfx_stroke_unit::world};
}

// The report of the frame, or an empty one when finish_frame() failed (the check before it then
// fails): the checks stay at the top level of each test, within three levels (GL-17).
[[nodiscard]] glintfx::gltfx_frame_2d_report
report_or_empty(const glintfx::gltfx_rslt<glintfx::gltfx_frame_2d_report> &finished) {
    return finished.has_value() ? finished.value() : glintfx::gltfx_frame_2d_report{};
}

[[nodiscard]] glintfx::gltfx_stroke_unit unknown_stroke_unit() {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    return static_cast<glintfx::gltfx_stroke_unit>(9);
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_a_filled_ellipse_reaches_the_card_as_its_fan) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_ellipse(k_circle, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    const glintfx::gltfx_frame_2d_report r = report_or_empty(report);
    GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{1});
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK(ends_add_up(r));
    GLINTFX_CHECK_EQ(first_draw_count(), 45);
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{16});
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 100.0F);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 100.0F);
    GLINTFX_CHECK_EQ(sent_vertex(1, 0), 110.0F);
    GLINTFX_CHECK_EQ(sent_vertex(1, 1), 100.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_the_curve_distance_given_to_create_sets_the_segments) {
    reset();
    renderer_2d_impl *renderer = make_with_curve_error(1.0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_ellipse(k_circle, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(first_draw_count(), 21);
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{8});
    renderer_2d_impl::destroy(renderer);
}

// S5-C2 (Q4, D-W8-572, D-W8-830): the rounded cap of a line reads the same curve distance. A line
// 40 thick has caps of radius 20: n = ceil(pi / acos(1 - e / 20)) is 20 at 0.25 (10 per cap, 4 + 2
// x 9 = 22 points, 60 indices) and 4 at 8 (2 per cap, 6 points, 12 indices).
GLINTFX_TEST(renderer_2d_impl_the_curve_distance_given_to_create_sets_the_segments_of_a_cap) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_line(k_line, line_style(40.0, glintfx::gltfx_line_cap::rounded), k_red,
                          k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{22});
    GLINTFX_CHECK_EQ(first_draw_count(), 60);
    renderer_2d_impl::destroy(renderer);
    reset();
    renderer = make_with_curve_error(8.0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_line(k_line, line_style(40.0, glintfx::gltfx_line_cap::rounded), k_red,
                          k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{6});
    GLINTFX_CHECK_EQ(first_draw_count(), 12);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_an_ellipse_is_placed_by_the_batch_transform_in_force) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 2.0, .y = 2.0},
    });
    renderer->fill_ellipse(glintfx::gltfx_ellipse_world{{50.0, 50.0}, 10.0, 10.0, {0.0}}, k_red,
                           k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(first_draw_count(), 60);
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 100.0F);
    GLINTFX_CHECK_EQ(sent_vertex(1, 0), 120.0F);
    GLINTFX_CHECK_EQ(sent_vertex(1, 1), 100.0F);
    renderer_2d_impl::destroy(renderer);
}

// The ring of an outline: the outer points, then the inner ones, at the same normal angles, the
// first at angle 0; six indices per angle. Thickness 2 in world unit around the circle of radius
// 10: the outer point at angle 0 is (111, 100), the inner one (109, 100).
GLINTFX_TEST(renderer_2d_impl_an_outlined_ellipse_reaches_the_card_as_its_ring) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_ellipse(k_circle, world_stroke(2.0), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report_or_empty(report).pieces_drawn, std::uint64_t{1});
    const std::size_t points = sent_vertex_count();
    const std::size_t angles = points / 2U;
    GLINTFX_CHECK(points >= 16U && points % 2U == 0U);
    GLINTFX_CHECK_EQ(first_draw_count(), static_cast<int>(6U * angles));
    GLINTFX_CHECK_EQ(sent_vertex(0, 0), 111.0F);
    GLINTFX_CHECK_EQ(sent_vertex(0, 1), 100.0F);
    GLINTFX_CHECK_EQ(sent_vertex(angles, 0), 109.0F);
    GLINTFX_CHECK_EQ(sent_vertex(angles, 1), 100.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_an_ellipse_refusal_is_counted_once_with_its_reason) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const double not_a_number = std::numeric_limits<double>::quiet_NaN();
    renderer->fill_ellipse(glintfx::gltfx_ellipse_world{{0.0, 0.0}, not_a_number, 1.0, {0.0}},
                           k_red, k_layer_0);
    renderer->fill_ellipse(glintfx::gltfx_ellipse_world{{0.0, 0.0}, -1.0, 1.0, {0.0}}, k_red,
                           k_layer_0);
    renderer->stroke_ellipse(k_circle, glintfx::gltfx_stroke{2.0, unknown_stroke_unit()}, k_red,
                             k_layer_0);
    renderer->stroke_ellipse(glintfx::gltfx_ellipse_world{{1.0e39, 0.0}, 1.0, 1.0, {0.0}},
                             world_stroke(2.0), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    const glintfx::gltfx_frame_2d_report r = report_or_empty(report);
    GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{4});
    GLINTFX_CHECK_EQ(r.pieces_refused, std::uint64_t{4});
    GLINTFX_CHECK_EQ(r.pieces_refused_not_a_number, std::uint64_t{1});
    GLINTFX_CHECK_EQ(r.pieces_refused_negative_size, std::uint64_t{1});
    GLINTFX_CHECK_EQ(r.pieces_refused_unknown_option, std::uint64_t{1});
    GLINTFX_CHECK_EQ(r.pieces_refused_pixel_position_out_of_range, std::uint64_t{1});
    GLINTFX_CHECK(r.first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number);
    GLINTFX_CHECK(ends_add_up(r));
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_an_ellipse_with_no_frame_open_is_counted_outside_the_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->fill_ellipse(k_circle, k_red, k_layer_0);
    renderer->stroke_ellipse(k_circle, world_stroke(2.0), k_red, k_layer_0);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report_or_empty(report).pieces_dropped_outside_frame, std::uint64_t{2});
    GLINTFX_CHECK_EQ(report_or_empty(report).pieces_submitted, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_filled_ellipse_of_radius_zero_is_a_drawn_piece_of_zero_area) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_ellipse(glintfx::gltfx_ellipse_world{{40.0, 30.0}, 0.0, 0.0, {0.0}}, k_red,
                           k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report_or_empty(report).pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report_or_empty(report).pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(sent_vertex(1, 0), 40.0F);
    GLINTFX_CHECK_EQ(sent_vertex(1, 1), 30.0F);
    renderer_2d_impl::destroy(renderer);
}

// ---------------------------------------------------------------------------------------------------------
// R2D-TEXTURE T5 (D-W8-671 a D-W8-679): the textured triangles in the frame machine, over a fake
// GL. The textures of texture_of() are 2 x 2 texels.
// ---------------------------------------------------------------------------------------------------------
namespace {

using glintfx::gltfx_textured_vertex_2d;

[[nodiscard]] gltfx_textured_vertex_2d textured_at(double x, double y, double u, double v) {
    return gltfx_textured_vertex_2d{{x, y}, gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, {u, v}};
}

// The square (0, 0) to (8, 8) reading the whole 2 x 2 texture, its corners by role.
[[nodiscard]] std::array<gltfx_textured_vertex_2d, 4> textured_square() {
    return {textured_at(0, 0, 0, 0), textured_at(8, 0, 2, 0), textured_at(8, 8, 2, 2),
            textured_at(0, 8, 0, 2)};
}

} // namespace

// An indexed textured call reaches the card as one piece, in one draw call with its texture on
// unit 0 and u_textured 1: each vertex with its texel coordinate divided by the texture's size
// (2 texels: 1 reads 0.5), q = 1, the tint premultiplied, in the order the indices name them.
GLINTFX_TEST(renderer_2d_impl_textured_triangles_reach_the_card_with_their_reads) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    const std::array<gltfx_textured_vertex_2d, 4> vertices{
        textured_at(0, 0, 0, 0), textured_at(8, 0, 2, 0), textured_at(8, 8, 2, 2),
        gltfx_textured_vertex_2d{{0.0, 8.0}, gltfx_rgba{1.0F, 0.5F, 0.25F, 0.5F}, {1.0, 0.5}}};
    const std::array<std::uint32_t, 6> indices{3U, 1U, 2U, 0U, 1U, 3U};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_indexed_textured_triangles(texture, vertices, indices, k_layer_0);
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(r.draw_calls, std::uint64_t{1});
    GLINTFX_CHECK_EQ(r.texture_switches, std::uint64_t{1});
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{77U}));
    GLINTFX_CHECK((card.textured_at_draw == std::vector<int>{1}));
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{6}));
    GLINTFX_CHECK(sent_vertex(1, 2) == 1.0F && sent_vertex(1, 3) == 0.0F &&
                  sent_vertex(1, 8) == 1.0F);
    GLINTFX_CHECK(sent_vertex(2, 2) == 1.0F && sent_vertex(2, 3) == 1.0F &&
                  sent_vertex(2, 8) == 1.0F);
    GLINTFX_CHECK(sent_vertex(3, 2) == 0.5F && sent_vertex(3, 3) == 0.25F &&
                  sent_vertex(3, 8) == 1.0F);
    GLINTFX_CHECK(sent_vertex(3, 4) == 0.5F && sent_vertex(3, 5) == 0.25F &&
                  sent_vertex(3, 6) == 0.125F && sent_vertex(3, 7) == 0.5F);
    GLINTFX_CHECK(sent_vertex(2, 0) == 8.0F && sent_vertex(2, 1) == 8.0F);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// R2D-TEXTURE-FILTER-PIXELART, item 9 of the r2 review: a TRIANGLE piece whose texture is pixel_art
// reaches the card with u_textured 3, not 1. The triangle hop in gl_frame_output.cpp (add_piece)
// is what carries the mode from the piece into the run's batch_state. Only triangles are drawn
// here, so no quad can answer for that hop.
GLINTFX_TEST(renderer_2d_impl_a_pixel_art_textured_triangle_reaches_the_card_as_value_3) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = new glintfx::texture_2d_impl{
        .access = renderer->texture_access(),
        .gl_name = 77U,
        .width = 2U,
        .height = 2U,
        .filter = glintfx::gltfx_texture_filter::pixel_art,
        .reduced_levels = 0U,
    };
    const std::array<gltfx_textured_vertex_2d, 3> triangle{
        textured_at(0, 0, 0, 0), textured_at(4, 0, 2, 0), textured_at(0, 4, 0, 2)};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_textured_triangles(texture, triangle, k_layer_0);
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(r.draw_calls, std::uint64_t{1});
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{77U}));
    GLINTFX_CHECK((card.textured_at_draw == std::vector<int>{3}));
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// A rectangle and a triangle call of the same texture, one after the other, are ONE draw call and
// one switch; a triangle call of another texture after them starts another (T5, D-W8-679).
GLINTFX_TEST(renderer_2d_impl_a_rectangle_and_a_triangle_call_of_one_texture_are_one_draw_call) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *first = texture_of(renderer, 77U);
    glintfx::texture_2d_impl *second = texture_of(renderer, 78U);
    const std::array<gltfx_textured_vertex_2d, 3> triangle{
        textured_at(0, 0, 0, 0), textured_at(4, 0, 2, 0), textured_at(0, 4, 0, 2)};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(first, paint_of(whole()), rect(10, 0, 4, 4), k_layer_0);
    renderer->fill_textured_triangles(first, triangle, k_layer_0);
    renderer->fill_textured_triangles(second, triangle, k_layer_0);
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{3});
    GLINTFX_CHECK_EQ(r.draw_calls, std::uint64_t{2});
    GLINTFX_CHECK_EQ(r.texture_switches, std::uint64_t{2});
    GLINTFX_CHECK((card.texture_at_draw == std::vector<GLuint>{77U, 78U}));
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{9, 3}));
    glintfx::draw2d::release_texture_object(second);
    glintfx::draw2d::release_texture_object(first);
    renderer_2d_impl::destroy(renderer);
}

namespace {

// One textured triangle call of the table below: its texture, its vertices, its indices (none: the
// unindexed method) and the reason it must give.
struct triangle_case {
    const glintfx::texture_2d_impl *texture = nullptr;
    std::span<const gltfx_textured_vertex_2d> vertices;
    std::span<const std::uint32_t> indices;
    gltfx_draw_2d_refusal expected = gltfx_draw_2d_refusal::none;
};

// The square with one value changed, kept alive for the table.
struct triangle_inputs {
    std::array<gltfx_textured_vertex_2d, 4> square = textured_square();
    std::array<gltfx_textured_vertex_2d, 4> nan_texel = textured_square();
    std::array<gltfx_textured_vertex_2d, 4> infinite_texel = textured_square();
    std::array<gltfx_textured_vertex_2d, 4> outside = textured_square();
    std::array<gltfx_textured_vertex_2d, 4> far = textured_square();
    std::array<std::uint32_t, 3> bad_index{0U, 1U, 4U};
    std::array<std::uint32_t, 3> fine{0U, 1U, 2U};
    triangle_inputs() {
        nan_texel[1].texel.y = std::numeric_limits<double>::quiet_NaN();
        infinite_texel[1].texel.x = std::numeric_limits<double>::infinity();
        outside[2].texel.x = 2.5;
        far[0].position.x = 1e300;
    }
};

// The rows in the order of the header: the structure, the values (a NaN texel, then an infinite
// one, each before the texture is asked), the texture, the texel range, the pixel range, and a
// call that passes them all. too_many_vertices has no row: this table builds no span of more
// than 2^32 vertices; triangle_list_check_test refuses that count, handed to it as a number.
std::array<triangle_case, 9> triangle_cases(const triangle_inputs &in, const two_owners &owners) {
    using enum gltfx_draw_2d_refusal;
    const auto tri = std::span<const gltfx_textured_vertex_2d>(in.square).first(3);
    return {{
        {owners.mine, in.square, {}, count_not_multiple_of_three},
        {nullptr, in.square, in.bad_index, index_out_of_range},
        {nullptr, in.nan_texel, in.fine, not_a_number},
        {nullptr, in.infinite_texel, in.fine, infinite},
        {nullptr, in.outside, in.fine, texture_not_open},
        {owners.theirs, in.outside, in.fine, texture_other_renderer},
        {owners.mine, in.outside, in.fine, region_out_of_range},
        {owners.mine, in.far, in.fine, pixel_position_out_of_range},
        {owners.mine, tri, {}, none},
    }};
}

} // namespace

// The reasons of a textured triangle call, each alone in a frame, in the order of the header
// (T5, D-W8-673); only the last row is drawn.
GLINTFX_TEST(renderer_2d_impl_textured_triangles_are_refused_for_the_first_reason_in_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const triangle_inputs inputs;
    const auto draw = [&](const triangle_case &row) {
        if (row.indices.empty()) {
            renderer->fill_textured_triangles(row.texture, row.vertices, k_layer_0);
        } else {
            renderer->fill_indexed_textured_triangles(row.texture, row.vertices, row.indices,
                                                      k_layer_0);
        }
    };
    GLINTFX_CHECK_EQ(rows_right(renderer, triangle_cases(inputs, owners), draw), 9);
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{3})); // only the last row was drawn
    close_two_owners(owners);
}

// N1 (QA round 1, IMPORTANTE-1): one invalid list, refused for the same first reason by
// fill_textured_triangles() and by fill_atlas_triangles(). Both calls share the checks of the span;
// a change to one of them, to another check, shows here. The four rows are the list reasons (the
// count, the index, a NaN and an infinity); the texture rows are not list reasons.
GLINTFX_TEST(renderer_2d_impl_a_bad_list_is_refused_the_same_way_by_both_triangle_calls) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    const triangle_inputs inputs;
    std::size_t same = 0;
    const std::array<triangle_case, 9> rows = triangle_cases(inputs, owners);
    for (std::size_t index = 0; index < 4; ++index) {
        const triangle_case &row = rows[index];
        const bool indexed = !row.indices.empty();
        const gltfx_draw_2d_refusal textured = reason_of_one(renderer, [&] {
            if (indexed) {
                renderer->fill_indexed_textured_triangles(row.texture, row.vertices, row.indices,
                                                          k_layer_0);
            } else {
                renderer->fill_textured_triangles(row.texture, row.vertices, k_layer_0);
            }
        });
        const glintfx::gltfx_rect_texel source{
            {0.0, 0.0},
            row.texture == nullptr
                ? glintfx::gltfx_vec2_texel{0.0, 0.0}
                : glintfx::gltfx_vec2_texel{static_cast<double>(row.texture->width),
                                            static_cast<double>(row.texture->height)}};
        const glintfx::draw2d::atlas_triangles_call call{
            row.texture, gltfx_draw_2d_refusal::none, source, row.vertices, row.indices, indexed};
        const gltfx_draw_2d_refusal atlas =
            reason_of_one(renderer, [&] { renderer->draw_atlas_triangles(call, k_layer_0); });
        same += (textured == row.expected && atlas == textured) ? 1U : 0U;
        if (atlas != textured) {
            std::println("lista {}: textured {} atlas {}", index,
                         glintfx::gltfx_draw_2d_refusal_name(textured),
                         glintfx::gltfx_draw_2d_refusal_name(atlas));
        }
    }
    std::println("listas invalidas: {} de 4 recusadas pelo mesmo motivo nas duas chamadas", same);
    GLINTFX_CHECK_EQ(same, std::size_t{4});
    close_two_owners(owners);
}

// An empty textured call is nothing, whatever the texture: no piece, no refusal, not counted
// outside a frame either; a call with vertices outside a frame is counted there (T5, D-W8-287).
GLINTFX_TEST(renderer_2d_impl_an_empty_textured_triangle_call_is_nothing_whatever_the_texture) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    const auto square = textured_square();
    const auto tri = std::span<const gltfx_textured_vertex_2d>(square).first(3);
    renderer->fill_textured_triangles(nullptr, {}, k_layer_0);  // outside, empty
    renderer->fill_textured_triangles(nullptr, tri, k_layer_0); // outside, counted
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_textured_triangles(nullptr, {}, k_layer_0);
    renderer->fill_indexed_textured_triangles(nullptr, square, {}, k_layer_0);
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_submitted, std::uint64_t{0});
    GLINTFX_CHECK_EQ(r.pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(r.pieces_dropped_outside_frame, std::uint64_t{1});
    renderer_2d_impl::destroy(renderer);
}

// ---- R2D-SHAPES S5-C1-fix1 (revisao N1 da S5-C1, IMPORTANTE-1 e IMPORTANTE-2) ------------------
// The layer: an ellipse is painted in ITS layer, as the rectangle outline is (S4-fix1). A red
// ellipse in layer 1, then a blue square in layer 0 submitted after it: the square is painted first
// (its four vertices are the first sent), and the ellipse's first vertex, its centre, is the fifth.
// The surface: a circle of radius 20000 pixels is in the cut regime (pi / acos(1 - 0.25 / 20000)
// is about 628, above 512; arc_parameters.hpp), where a quarter whose hull misses the surface of
// the frame, 800 columns by 600 rows here (fake_surface_size()), grown by 1 pixel, is drawn as its
// chord. Centred at (400, 20605), the top of the circle is at row 605, below row 601: the four
// quarters miss, and the fan is the centre and the four quarter points, 5 vertices and 12 indices.
// Centred at (20700, 300), its leftmost point is at column 700, within the 800 columns: the quarter
// that touches the surface is cut finer, and the fan has more than those 5 vertices.
namespace {

// True when the blue square of layer 0 is the first piece sent, before the red piece of layer 1
// that starts at the fifth vertex.
[[nodiscard]] bool blue_square_of_layer_0_before_the_red_piece() {
    return sent_vertex(0, 6) == 1.0F && sent_vertex(4, 4) == 1.0F && sent_vertex(4, 6) == 0.0F;
}

constexpr double k_large_radius = 20000.0;

} // namespace

GLINTFX_TEST(renderer_2d_impl_a_filled_ellipse_is_painted_in_its_layer) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_ellipse(k_circle, k_red, k_layer_1);
    renderer->fill_rect(rect(95.0, 95.0, 10.0, 10.0), k_blue, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(blue_square_of_layer_0_before_the_red_piece());
    GLINTFX_CHECK_EQ(sent_vertex(4, 0), 100.0F); // the centre of the circle
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_an_outlined_ellipse_is_painted_in_its_layer) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->stroke_ellipse(k_circle, world_stroke(2.0), k_red, k_layer_1);
    renderer->fill_rect(rect(105.0, 95.0, 10.0, 10.0), k_blue, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(blue_square_of_layer_0_before_the_red_piece());
    GLINTFX_CHECK_EQ(sent_vertex(4, 0), 111.0F); // the outer point of the ring at angle 0
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_large_ellipse_below_the_rows_of_the_surface_is_its_four_chords) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_ellipse(
        glintfx::gltfx_ellipse_world{{400.0, 20605.0}, k_large_radius, k_large_radius, {0.0}},
        k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{5});
    GLINTFX_CHECK_EQ(first_draw_count(), 12);
    GLINTFX_CHECK_EQ(sent_vertex(1, 0), 20400.0F); // t = 0, the point at +x
    GLINTFX_CHECK_EQ(sent_vertex(1, 1), 20605.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_a_large_ellipse_within_the_columns_of_the_surface_is_cut_finer) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_ellipse(
        glintfx::gltfx_ellipse_world{{20700.0, 300.0}, k_large_radius, k_large_radius, {0.0}},
        k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(sent_vertex_count() > std::size_t{5});
    GLINTFX_CHECK_EQ(first_draw_count(), static_cast<int>(3U * (sent_vertex_count() - 1U)));
    renderer_2d_impl::destroy(renderer);
}

namespace {

glintfx::gltfx_image_resolution
impl_test_resolver(void *, const glintfx::gltfx_image_reference *) noexcept {
    return {};
}

} // namespace

// R2D-IMAGE-RESOLVER R2b: the frame machine keeps the resolver it was given and hands back the one
// installed before; the question itself is image_resolution_test's.
GLINTFX_TEST(renderer_2d_impl_keeps_the_installed_image_resolver) {
    reset();
    renderer_2d_impl *renderer = make(true);
    int resolver_context = 0; // not `context`: the fixture's fake_context is a global of that name
    const glintfx::gltfx_image_resolver none =
        renderer->set_image_resolver({impl_test_resolver, &resolver_context});
    GLINTFX_CHECK(none.function == nullptr);
    GLINTFX_CHECK(none.context == nullptr);
    const glintfx::gltfx_image_resolver previous = renderer->set_image_resolver({});
    GLINTFX_CHECK(previous.function == &impl_test_resolver);
    GLINTFX_CHECK(previous.context == static_cast<void *>(&resolver_context));
    renderer_2d_impl::destroy(renderer);
}

namespace {

glintfx::gltfx_image_resolution
impl_test_other_resolver(void *, const glintfx::gltfx_image_reference *) noexcept {
    return {};
}

} // namespace

// R2D-IMAGE-RESOLVER R2b-fix1: the resolver belongs to ONE renderer (renderer_2d.hpp, "the resolver
// of this renderer"). Two renderers alive at once: installing in the first never reaches the
// second, and each hands back the one installed in it, never the other's.
GLINTFX_TEST(renderer_2d_impl_two_renderers_keep_their_own_image_resolver) {
    reset();
    renderer_2d_impl *first_renderer = make(true);
    renderer_2d_impl *second_renderer = make(true);
    int first_resolver_context = 0;
    int second_resolver_context = 0;
    (void)first_renderer->set_image_resolver({impl_test_resolver, &first_resolver_context});
    const glintfx::gltfx_image_resolver second_none =
        second_renderer->set_image_resolver({impl_test_other_resolver, &second_resolver_context});
    GLINTFX_CHECK(second_none.function == nullptr);
    GLINTFX_CHECK(second_none.context == nullptr);
    const glintfx::gltfx_image_resolver first_back = first_renderer->set_image_resolver({});
    GLINTFX_CHECK(first_back.function == &impl_test_resolver);
    GLINTFX_CHECK(first_back.context == static_cast<void *>(&first_resolver_context));
    const glintfx::gltfx_image_resolver second_back = second_renderer->set_image_resolver({});
    GLINTFX_CHECK(second_back.function == &impl_test_other_resolver);
    GLINTFX_CHECK(second_back.context == static_cast<void *>(&second_resolver_context));
    renderer_2d_impl::destroy(second_renderer);
    renderer_2d_impl::destroy(first_renderer);
}

namespace {

constexpr glintfx::gltfx_rgba k_shade{0.0F, 0.0F, 0.0F, 0.5F};

glintfx::gltfx_quad_world shadow_square(double x) {
    return glintfx::gltfx_quad_world{{x, 0.0}, {x + 4.0, 0.0}, {x + 4.0, 4.0}, {x, 4.0}};
}

} // namespace

// R2D-SPRITE-SHADE H3b (the audit, sec. 2 and 4.2): fill_shadow() is one piece, kept in its own
// run with the stencil role shadow. A rectangle, a shadow and a rectangle on one layer are three
// pieces and FOUR draw calls: the first rectangle plain; the stencil cleared once, then the shadow
// marking (stencil test on, color on, discard 1); the second rectangle painted (discard 0), then
// releasing the marks where it is opaque (stencil test on, color OFF, discard 2).
GLINTFX_TEST(renderer_2d_impl_a_shadow_is_one_piece_with_the_stencil_passes_of_its_segment) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 4, 4), k_red, k_layer_0);
    renderer->fill_shadow(shadow_square(2.0), k_shade, k_layer_0);
    renderer->fill_rect(rect(4, 0, 4, 4), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const auto report = renderer->last_frame_report();
    GLINTFX_CHECK(report.pieces_submitted == 3U && report.pieces_drawn == 3U);
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{4});
    GLINTFX_CHECK((card.stencil_discard_at_draw == std::vector<int>{0, 1, 0, 2}));
    GLINTFX_CHECK((card.stencil_test_at_draw == std::vector<bool>{false, true, false, true}));
    GLINTFX_CHECK((card.color_at_draw == std::vector<bool>{true, true, true, false}));
    GLINTFX_CHECK_EQ(card.stencil_clears, 1);
    renderer_2d_impl::destroy(renderer);
}

// R2D-SPRITE-SHADE H3b (the audit, sec. 2): a shadow is refused as ONE piece, counted, for a corner
// or a tint that is not a finite number: not_a_number first, then infinite.
GLINTFX_TEST(renderer_2d_impl_a_shadow_refused_for_a_value_counts_once_by_its_reason) {
    reset();
    renderer_2d_impl *renderer = make(true);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_shadow(glintfx::gltfx_quad_world{{0, 0}, {nan, 0}, {1, inf}, {0, 1}}, k_shade,
                          k_layer_0);
    renderer->fill_shadow(glintfx::gltfx_quad_world{{0, 0}, {1, 0}, {1, inf}, {0, 1}}, k_shade,
                          k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const auto report = renderer->last_frame_report();
    GLINTFX_CHECK(report.pieces_submitted == 2U && report.pieces_refused == 2U);
    GLINTFX_CHECK(report.first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number);
    GLINTFX_CHECK(report.pieces_refused_not_a_number == 1U && report.pieces_refused_infinite == 1U);
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

// R2D-SPRITE-SHADE H3b-2 (D-W8-1328): on a surface with no stencil bits a shadow is refused as ONE
// piece, by its own reason, and nothing reaches the stencil; a value names itself first, and the
// pixel range comes after. An ordinary piece on the same surface is drawn as always.
GLINTFX_TEST(renderer_2d_impl_a_shadow_on_a_surface_with_no_stencil_is_refused_by_its_reason) {
    reset();
    card.surface_stencil_type = 0; // GL_NONE
    renderer_2d_impl *renderer = make(true);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->fill_shadow(glintfx::gltfx_quad_world{{nan, 0}, {1, 0}, {1, 1}, {0, 1}}, k_shade,
                          k_layer_0);
    renderer->fill_shadow(shadow_square(0.0), k_shade, k_layer_0);
    renderer->fill_shadow(shadow_square(1e300), k_shade, k_layer_0); // beyond the pixel range
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const auto report = renderer->last_frame_report();
    GLINTFX_CHECK(report.pieces_submitted == 4U && report.pieces_drawn == 1U);
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{3});
    GLINTFX_CHECK(report.first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number);
    GLINTFX_CHECK_EQ(report.pieces_refused_not_a_number, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_stencil_unavailable, std::uint64_t{2});
    GLINTFX_CHECK_EQ(report.pieces_refused_pixel_position_out_of_range, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.shadow_segments, std::uint64_t{0});
    GLINTFX_CHECK_EQ(card.stencil_clears, 0);
    renderer_2d_impl::destroy(renderer);
}

// R2D-SPRITE-SHADE H3b-2 (D-W8-1328): on a surface with stencil bits, a shadow beyond the pixel
// range is refused by that reason, once: the surface is not the reason.
GLINTFX_TEST(renderer_2d_impl_a_shadow_on_a_surface_with_stencil_is_not_refused_for_it) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_shadow(shadow_square(1e300), k_shade, k_layer_0);
    renderer->fill_shadow(shadow_square(0.0), k_shade, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const auto report = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(report.pieces_refused_pixel_position_out_of_range, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_stencil_unavailable, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{1});
    renderer_2d_impl::destroy(renderer);
}

// R2D-SPRITE-SHADE H3b-2 (D-W8-322): shadow_segments counts the segments that drew a shadow, at the
// barrier that closes them: a flush with one, a begin_batch() that does not end it, a segment with
// no shadow, a segment whose shadow was refused, and the finish_frame() that closes the last.
GLINTFX_TEST(renderer_2d_impl_shadow_segments_counts_at_the_barrier_that_closes_each) {
    reset();
    renderer_2d_impl *renderer = make(true);
    const double inf = std::numeric_limits<double>::infinity();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_shadow(shadow_square(0.0), k_shade, k_layer_0);
    renderer->begin_batch();
    renderer->fill_shadow(shadow_square(4.0), k_shade, k_layer_0);
    renderer->flush(); // one, whatever the transforms
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->flush(); // no shadow
    renderer->fill_shadow(glintfx::gltfx_quad_world{{inf, 0}, {1, 0}, {1, 1}, {0, 1}}, k_shade,
                          k_layer_0);
    renderer->flush(); // only a refused one
    renderer->fill_shadow(shadow_square(8.0), k_shade, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(renderer->last_frame_report().shadow_segments, std::uint64_t{2});
    GLINTFX_CHECK_EQ(card.stencil_clears, 2);
    renderer_2d_impl::destroy(renderer);
}

// R2D-SPRITE-SHADE H3b-2 (D-W8-322): a flush the card refuses counts no segment, as for draw_calls.
GLINTFX_TEST(renderer_2d_impl_a_refused_flush_counts_no_shadow_segment) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_shadow(shadow_square(0.0), k_shade, k_layer_0);
    card.error_from_draw = k_out_of_memory;
    GLINTFX_CHECK(renderer->finish_frame().has_error());
    const auto report = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.shadow_segments, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

// R2D-CLEAR-MASK-TEST (D-W8-1488): each glClear asks for its own buffer ALONE. begin_frame() clears
// the color, never the stencil or the depth of the consumer; the first shadow of a segment clears
// the stencil, never the color already painted. The masks are the whole value, as literals.
GLINTFX_TEST(renderer_2d_impl_each_clear_asks_for_its_own_buffer_alone) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    renderer->fill_shadow(shadow_square(0.0), k_shade, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK((card.clear_masks == std::vector<GLbitfield>{0x00004000U, 0x00000400U}));
    renderer_2d_impl::destroy(renderer);
}

// R2D-SPRITE-SHADE H3b-3: a silhouette is one piece, the shadow's passes with the third value of
// u_textured and its texture bound: a rectangle, a silhouette and a rectangle are three pieces and
// four draw calls, and two texture switches (to the texture, and back to none).
GLINTFX_TEST(renderer_2d_impl_a_silhouette_is_one_piece_with_the_passes_of_a_shadow) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 4, 4), k_red, k_layer_0);
    renderer->draw_shadow_texture(owners.mine, paint_of(whole()), shadow_square(2.0), k_layer_0);
    renderer->fill_rect(rect(4, 0, 4, 4), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const auto report = renderer->last_frame_report();
    GLINTFX_CHECK(report.pieces_submitted == 3U && report.pieces_drawn == 3U);
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{4});
    GLINTFX_CHECK_EQ(report.texture_switches, std::uint64_t{2});
    GLINTFX_CHECK_EQ(report.shadow_segments, std::uint64_t{1});
    GLINTFX_CHECK((card.textured_at_draw == std::vector<int>{0, 2, 0, 0}));
    GLINTFX_CHECK((card.stencil_discard_at_draw == std::vector<int>{0, 1, 0, 2}));
    GLINTFX_CHECK_EQ(card.stencil_clears, 1);
    close_two_owners(owners);
}

namespace {

// Each of the reasons of a silhouette, alone in a frame.
[[nodiscard]] gltfx_draw_2d_refusal
first_refusal_of_silhouette(renderer_2d_impl *renderer, const glintfx::texture_2d_impl *texture,
                            const glintfx::gltfx_texture_paint &paint,
                            const glintfx::gltfx_quad_world &shadow) {
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_shadow_texture(texture, paint, shadow, k_layer_0);
    (void)renderer->finish_frame();
    return renderer->last_frame_report().first_refusal;
}

} // namespace

// R2D-SPRITE-SHADE H3b-3: the reasons of draw_texture_quad(), in its order, and the shape after
// them.
GLINTFX_TEST(renderer_2d_impl_a_silhouette_is_refused_for_the_first_reason_in_order) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    using enum gltfx_draw_2d_refusal;
    const glintfx::gltfx_quad_world three_on_a_line{{0, 0}, {2, 0}, {4, 0}, {0, 4}};
    GLINTFX_CHECK(first_refusal_of_silhouette(
                      renderer, nullptr, paint_of(whole()),
                      glintfx::gltfx_quad_world{{k_nan, 0}, {1, 0}, {1, 1}, {0, 1}}) ==
                  not_a_number);
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, nullptr, paint_of(whole()),
                                              shadow_square(0)) == texture_not_open);
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.theirs, paint_of(whole()),
                                              shadow_square(0)) == texture_other_renderer);
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.mine, paint_of(outside()),
                                              three_on_a_line) == region_out_of_range);
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.mine, paint_of(whole()),
                                              three_on_a_line) == degenerate_quad);
    // Far, and with an area: at k_far a square of 4 lies on one line in double precision.
    const glintfx::gltfx_quad_world far_away{
        {k_far, 0}, {2 * k_far, 0}, {2 * k_far, k_far}, {k_far, k_far}};
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.mine, paint_of(whole()), far_away) ==
                  pixel_position_out_of_range);
    close_two_owners(owners);
}

// R2D-SPRITE-SHADE H3b-3 (D-W8-1328): on a surface with no stencil bits, the texture's reasons
// first and then the surface, whatever the shape: three corners on a line and all four.
GLINTFX_TEST(renderer_2d_impl_a_silhouette_on_a_surface_with_no_stencil_is_refused_by_its_reason) {
    reset();
    card.surface_stencil_type = 0; // GL_NONE
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    using enum gltfx_draw_2d_refusal;
    const glintfx::gltfx_quad_world on_one_line{{0, 0}, {2, 0}, {4, 0}, {6, 0}};
    const glintfx::gltfx_quad_world three_on_a_line{{0, 0}, {2, 0}, {4, 0}, {0, 4}};
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.mine, paint_of(outside()),
                                              on_one_line) == region_out_of_range);
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.mine, paint_of(whole()),
                                              shadow_square(0)) == stencil_unavailable);
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.mine, paint_of(whole()),
                                              on_one_line) == stencil_unavailable);
    GLINTFX_CHECK(first_refusal_of_silhouette(renderer, owners.mine, paint_of(whole()),
                                              three_on_a_line) == stencil_unavailable);
    close_two_owners(owners);
}

// R2D-SPRITE-SHADE H3b-3 (D-W8-1553): four corners on one line, a sun overhead, are not refused:
// one piece, drawn, of one colour (no texture is bound for it), and the segment counts.
GLINTFX_TEST(renderer_2d_impl_a_silhouette_on_one_line_is_drawn_and_covers_no_pixel) {
    reset();
    const two_owners owners = open_two_owners();
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_shadow_texture(owners.mine, paint_of(whole()),
                                  glintfx::gltfx_quad_world{{0, 0}, {2, 0}, {4, 0}, {6, 0}},
                                  k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const auto report = renderer->last_frame_report();
    GLINTFX_CHECK(report.pieces_submitted == 1U && report.pieces_drawn == 1U);
    GLINTFX_CHECK_EQ(report.pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.shadow_segments, std::uint64_t{1});
    GLINTFX_CHECK((card.textured_at_draw == std::vector<int>{0}));
    close_two_owners(owners);
}

// R2D-SPRITE-SHADE H3b: every flush starts with u_stencil_discard at 0 (a uniform keeps its value
// in the program between flushes): a flush that ended marking a shadow leaves it at 1, and the
// rectangle of the next flush is drawn with 0.
GLINTFX_TEST(renderer_2d_impl_each_flush_starts_with_u_stencil_discard_at_zero) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_shadow(shadow_square(0.0), k_shade, k_layer_0);
    renderer->flush();
    renderer->fill_rect(rect(1, 0, 1, 1), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK((card.stencil_discard_at_draw == std::vector<int>{1, 0}));
    renderer_2d_impl::destroy(renderer);
}

// R2D-SPRITE-SHADE H3b-1-fix1 (the review of H3b-1): a shadow that does not fit for lack of
// memory is counted in pieces_dropped_out_of_memory and is the error of the frame, as an
// ordinary piece is. The sibling case, for rectangles:
// renderer_2d_impl_a_piece_dropped_for_lack_of_memory_is_counted_and_is_the_error.
// Every shadow asked for ends drawn or dropped: none is lost uncounted, none is counted twice.
GLINTFX_TEST(renderer_2d_impl_a_shadow_dropped_for_lack_of_memory_is_counted_and_is_the_error) {
    reset();
    deny_growth = false;
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 1,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    // From here the storage cannot grow: what fits is drawn, the rest is counted.
    deny_growth = true;
    for (int i = 0; i < 100; ++i) {
        renderer->fill_shadow(shadow_square(static_cast<double>(i)), k_shade, k_layer_0);
    }
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_submitted, std::uint64_t{100});
    GLINTFX_CHECK(last.pieces_dropped_out_of_memory > 0);
    GLINTFX_CHECK(last.pieces_drawn > 0);
    GLINTFX_CHECK_EQ(last.pieces_drawn + last.pieces_dropped_out_of_memory, std::uint64_t{100});
    GLINTFX_CHECK(ends_add_up(last));
    renderer_2d_impl::destroy(renderer);
}

// S5C-SHAPE-OOM-COUNT: a line dropped for lack of memory is counted in
// pieces_dropped_out_of_memory and is the error of the frame, as a shadow is. The line keeps its
// triangles through keep_shape_triangles(), the counting the rectangle outlines and the ellipses
// share. The line's area is fixed storage, but the triangle stores (vertex_store, index_store,
// read_store) and the piece list both grow on add: the denial hits whichever grows first.
GLINTFX_TEST(renderer_2d_impl_a_line_dropped_for_lack_of_memory_is_counted_and_is_the_error) {
    reset();
    deny_growth = false;
    const gl_function_table table = fake_table();
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 1,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    // Without a warm-up, the triangle stores (vertex_store, index_store, read_store) start empty,
    // with no default reserve (the rectangles' quads sit in the piece list, which create()
    // reserves). Reserving a piece does not reach them. The first line grows vertex_store and
    // index_store while growth is allowed; read_store grows only for textured pieces. From here
    // the storage cannot grow: what fits is drawn, the rest is counted.
    renderer->stroke_line(glintfx::gltfx_segment_world{{0.0, 10.0}, {40.0, 10.0}},
                          line_style(4.0, glintfx::gltfx_line_cap::flat), k_red, k_layer_0);
    deny_growth = true;
    for (int i = 1; i < 100; ++i) {
        const double x = static_cast<double>(i);
        renderer->stroke_line(glintfx::gltfx_segment_world{{x, 10.0}, {x + 40.0, 10.0}},
                              line_style(4.0, glintfx::gltfx_line_cap::flat), k_red, k_layer_0);
    }
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_submitted, std::uint64_t{100});
    GLINTFX_CHECK(last.pieces_dropped_out_of_memory > 0);
    GLINTFX_CHECK(last.pieces_drawn > 0);
    GLINTFX_CHECK_EQ(last.pieces_drawn + last.pieces_dropped_out_of_memory, std::uint64_t{100});
    GLINTFX_CHECK(ends_add_up(last));
    renderer_2d_impl::destroy(renderer);
}

// ---------------------------------------------------------------------------------------------------------
// API-CONV-BORROWED-SPAN (docs/api-conventions.md R11): a list lent to a triangle call is read only
// during the call. Each case overwrites its lists right after the call, while the frame is still
// open, and reads at finish_frame() what reached the card: the vertices and the indices the lists
// held DURING the call. A library that kept the span and read it at the flush would send the new
// values. The lists are overwritten, never freed: reading freed memory is undefined behaviour and
// can pass by chance, while reading an overwritten list gives the new values every time.
// ---------------------------------------------------------------------------------------------------------
namespace {

// What every lent vertex is overwritten with: a place, a colour and a texel no case below lends.
[[nodiscard]] glintfx::gltfx_vertex_2d_world overwritten_corner() {
    return glintfx::gltfx_vertex_2d_world{{70.0, 80.0}, k_blue};
}
[[nodiscard]] gltfx_textured_vertex_2d overwritten_textured_corner() {
    return gltfx_textured_vertex_2d{{70.0, 80.0}, k_blue, {1.0, 1.0}};
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_fill_triangles_reads_its_list_only_during_the_call) {
    reset();
    renderer_2d_impl *renderer = make(true);
    std::array<glintfx::gltfx_vertex_2d_world, 3> lent{corner_at(1.0, 2.0), corner_at(3.0, 4.0),
                                                       corner_at(5.0, 6.0)};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_triangles(lent, k_layer_0);
    lent.fill(overwritten_corner());
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{3}));
    GLINTFX_CHECK(sent_vertex(0, 0) == 1.0F && sent_vertex(0, 1) == 2.0F);
    GLINTFX_CHECK(sent_vertex(1, 0) == 3.0F && sent_vertex(1, 1) == 4.0F);
    GLINTFX_CHECK(sent_vertex(2, 0) == 5.0F && sent_vertex(2, 1) == 6.0F);
    // The red that was lent, never the blue written over it ({r, g, b, a} are fields 4 to 7).
    GLINTFX_CHECK(sent_vertex(2, 4) == 1.0F && sent_vertex(2, 6) == 0.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_fill_indexed_triangles_reads_its_lists_only_during_the_call) {
    reset();
    renderer_2d_impl *renderer = make(true);
    std::array<glintfx::gltfx_vertex_2d_world, 4> lent{corner_at(0.0, 0.0), corner_at(8.0, 0.0),
                                                       corner_at(8.0, 8.0), corner_at(0.0, 8.0)};
    std::array<std::uint32_t, 6> lent_indices{0U, 1U, 2U, 0U, 2U, 3U};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_indexed_triangles(lent, lent_indices, k_layer_0);
    lent.fill(overwritten_corner());
    lent_indices = {3U, 2U, 1U, 3U, 1U, 0U};
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{6}));
    GLINTFX_CHECK(sent_vertex(1, 0) == 8.0F && sent_vertex(1, 1) == 0.0F);
    GLINTFX_CHECK(sent_vertex(3, 0) == 0.0F && sent_vertex(3, 1) == 8.0F);
    GLINTFX_CHECK((sent_indices() == std::vector<std::uint32_t>{0U, 1U, 2U, 0U, 2U, 3U}));
    renderer_2d_impl::destroy(renderer);
}

// The texel coordinates reach the card divided by the size of the texture, 2 texels: 2 reads 1.
GLINTFX_TEST(renderer_2d_impl_fill_textured_triangles_reads_its_list_only_during_the_call) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    std::array<gltfx_textured_vertex_2d, 3> lent{textured_at(0, 0, 0, 0), textured_at(4, 0, 2, 0),
                                                 textured_at(0, 4, 0, 2)};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_textured_triangles(texture, lent, k_layer_0);
    lent.fill(overwritten_textured_corner());
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{3}));
    GLINTFX_CHECK(sent_vertex(1, 0) == 4.0F && sent_vertex(1, 1) == 0.0F);
    GLINTFX_CHECK(sent_vertex(1, 2) == 1.0F && sent_vertex(1, 3) == 0.0F);
    GLINTFX_CHECK(sent_vertex(2, 0) == 0.0F && sent_vertex(2, 1) == 4.0F);
    GLINTFX_CHECK(sent_vertex(2, 2) == 0.0F && sent_vertex(2, 3) == 1.0F);
    // The white tint that was lent, never the blue written over it.
    GLINTFX_CHECK(sent_vertex(2, 4) == 1.0F && sent_vertex(2, 5) == 1.0F);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_fill_indexed_textured_triangles_reads_lists_only_during_the_call) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_of(renderer, 77U);
    std::array<gltfx_textured_vertex_2d, 4> lent = textured_square();
    std::array<std::uint32_t, 6> lent_indices{0U, 1U, 2U, 0U, 2U, 3U};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_indexed_textured_triangles(texture, lent, lent_indices, k_layer_0);
    lent.fill(overwritten_textured_corner());
    lent_indices = {3U, 2U, 1U, 3U, 1U, 0U};
    const glintfx::gltfx_frame_2d_report r = report_or_empty(renderer->finish_frame());
    GLINTFX_CHECK_EQ(r.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK((card.draw_counts == std::vector<int>{6}));
    GLINTFX_CHECK(sent_vertex(2, 0) == 8.0F && sent_vertex(2, 1) == 8.0F);
    GLINTFX_CHECK(sent_vertex(2, 2) == 1.0F && sent_vertex(2, 3) == 1.0F);
    GLINTFX_CHECK(sent_vertex(3, 0) == 0.0F && sent_vertex(3, 1) == 8.0F);
    GLINTFX_CHECK((sent_indices() == std::vector<std::uint32_t>{0U, 1U, 2U, 0U, 2U, 3U}));
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// ---- R2D-NINEPATCH N5b-1: the frame through renderer_2d_impl::draw_nine_patch() ----------------

namespace {

constexpr std::size_t k_frame_stride = 52; // 9 common floats, then the 4 limits (N5a)
constexpr std::size_t k_common_stride = 36;

glintfx::texture_2d_impl *texture_sized_of(renderer_2d_impl *renderer, GLuint name,
                                           std::uint32_t width, std::uint32_t height) {
    return new glintfx::texture_2d_impl{
        .access = renderer->texture_access(),
        .gl_name = name,
        .width = width,
        .height = height,
        .filter = glintfx::gltfx_texture_filter::linear,
        .reduced_levels = 0U,
    };
}

glintfx::gltfx_nine_patch_paint
frame_paint(glintfx::gltfx_rect_texel source, glintfx::gltfx_nine_patch patch,
            gltfx_texture_mirror mirror = gltfx_texture_mirror::none) {
    return glintfx::gltfx_nine_patch_paint{glintfx::gltfx_texture_region{source, mirror}, patch,
                                           glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}};
}

// The base frame of N5b: cuts 1, 2, 3, 4 (top, right, bottom, left) and widths 2, 4, 6, 8.
glintfx::gltfx_nine_patch base_patch() {
    glintfx::gltfx_nine_patch patch{};
    patch.slices = {1.0, 2.0, 3.0, 4.0};
    patch.border_widths = {2.0, 4.0, 6.0, 8.0};
    return patch;
}

// The record of the FRAME buffer: the sent bytes whose size is a whole number of 52-byte vertices
// and not of 36-byte ones (the common buffer). Empty when no frame was sent.
// The size rule first, unchanged for every record it can tell apart. Only when NO record is told
// apart by size does the fallback take the buffer of the draw: the LAST UPLOAD before that draw
// (draw_buffers). A frame record whose size is also a multiple of the common stride (13104 bytes =
// 364 * 36 = 252 * 52) must not vanish. LIMITATION, measured (G3 probe): the fake has no VAO
// state, so the buffer last uploaded is not necessarily the one the draw reads. There the bound
// buffer at the draw was 5 and the frame's upload went to 11. Decision of the lead (N7b): keep the
// last upload and do not model the VAO. The fallback is therefore an approximation for this case.
std::vector<unsigned char> frame_record() {
    for (const auto &entry : card.sent_by_buffer) {
        const std::size_t size = entry.second.size();
        if (size > 0 && size % k_frame_stride == 0 && size % k_common_stride != 0) {
            return entry.second;
        }
    }
    for (const GLuint buffer : card.draw_buffers) {
        const auto found = card.sent_by_buffer.find(buffer);
        if (found != card.sent_by_buffer.end() && !found->second.empty() &&
            found->second.size() % k_frame_stride == 0) {
            return found->second;
        }
    }
    return {};
}

// The record of the COMMON buffer: the one whose size is a whole number of 36-byte vertices and
// not of 52-byte ones. Empty when nothing common was sent.
std::vector<unsigned char> common_record() {
    for (const auto &entry : card.sent_by_buffer) {
        const std::size_t size = entry.second.size();
        if (size > 0 && size % k_common_stride == 0 && size % k_frame_stride != 0) {
            return entry.second;
        }
    }
    return {};
}

glintfx::gltfx_rect_texel texel(double x, double y, double w, double h) {
    return glintfx::gltfx_rect_texel{{x, y}, {w, h}};
}

float field_of(const std::vector<unsigned char> &bytes, std::size_t stride, std::size_t vertex,
               std::size_t field) {
    float value = -12345.0F;
    const std::size_t at = vertex * stride + field * sizeof(float);
    if (at + sizeof(float) <= bytes.size()) {
        std::memcpy(&value, bytes.data() + at, sizeof(float));
    }
    return value;
}

} // namespace

// N5b-1 (B2 precondition): a null texture is refused as texture_not_open, never read.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_null_texture_is_refused_before_it_is_read) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(nullptr, frame_paint(texel(0, 0, 16, 16), base_patch()),
                              rect(100, 200, 64, 48), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK(report.value().first_refusal == glintfx::gltfx_draw_2d_refusal::texture_not_open);
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B6/B1: a base frame (16x16, slices 1-4, borders 2/4/6/8, no centre) is 8 quads of 4
// vertices inside its rect (100..164 x 200..248), and the frame is ONE piece drawn.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_base_frame_is_eight_quads_in_its_rect_and_one_piece) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(100, 200, 64, 48), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    const std::vector<unsigned char> bytes = frame_record();
    GLINTFX_CHECK_EQ(bytes.size(), std::size_t{8} * std::size_t{4} * k_frame_stride);
    float min_x = 1.0e30F;
    float max_x = -1.0e30F;
    float min_y = 1.0e30F;
    float max_y = -1.0e30F;
    for (std::size_t v = 0; v < bytes.size() / k_frame_stride; ++v) {
        min_x = std::min(min_x, field_of(bytes, k_frame_stride, v, 0));
        max_x = std::max(max_x, field_of(bytes, k_frame_stride, v, 0));
        min_y = std::min(min_y, field_of(bytes, k_frame_stride, v, 1));
        max_y = std::max(max_y, field_of(bytes, k_frame_stride, v, 1));
    }
    GLINTFX_CHECK(min_x == 100.0F);
    GLINTFX_CHECK(max_x == 164.0F);
    GLINTFX_CHECK(min_y == 200.0F);
    GLINTFX_CHECK(max_y == 248.0F);
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B9: flip_left_right (mirror 1) reflects the finished frame about x = 132. The borders
// 100..108 and 160..164 become 156..164 and 100..104: x = 104 and 156 appear, 108 and 160 do not.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_mirror_reflects_the_finished_frame) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(frame,
                              frame_paint(texel(0, 0, 16, 16), base_patch(),
                                          glintfx::gltfx_texture_mirror::flip_left_right),
                              rect(100, 200, 64, 48), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const std::vector<unsigned char> bytes = frame_record();
    bool has_104 = false;
    bool has_156 = false;
    bool has_108 = false;
    bool has_160 = false;
    for (std::size_t v = 0; v < bytes.size() / k_frame_stride; ++v) {
        const float x = field_of(bytes, k_frame_stride, v, 0);
        has_104 = has_104 || x == 104.0F;
        has_156 = has_156 || x == 156.0F;
        has_108 = has_108 || x == 108.0F;
        has_160 = has_160 || x == 160.0F;
    }
    GLINTFX_CHECK(has_104);
    GLINTFX_CHECK(has_156);
    GLINTFX_CHECK(!has_108);
    GLINTFX_CHECK(!has_160);
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B7 (order section 2.1, leitura A): the middle tile of a 32x16 texture with the middle
// part at u 4..12 and v 2..10 reads u (4.5/32; 11.5/32) and v (2.5/16; 9.5/16); the corner reads
// (0; 1) on both axes.
GLINTFX_TEST(renderer_2d_impl_nine_patch_the_limits_are_the_part_not_the_tile) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 32U, 16U);
    glintfx::gltfx_nine_patch patch{};
    patch.slices = {2.0, 20.0, 6.0, 4.0};
    patch.border_widths = {2.0, 4.0, 6.0, 8.0};
    patch.repeat_horizontal = glintfx::gltfx_nine_patch_repeat::repeat;
    patch.repeat_vertical = glintfx::gltfx_nine_patch_repeat::repeat;
    patch.fill_center = true;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 32, 16), patch, glintfx::gltfx_texture_mirror::none),
        rect(100, 200, 64, 48), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const std::vector<unsigned char> bytes = frame_record();
    const std::size_t count = bytes.size() / k_frame_stride;
    bool middle_found = false;
    bool corner_ok = false;
    for (std::size_t v = 0; v + 3 < count; v += 4) {
        const float u_min = field_of(bytes, k_frame_stride, v, 9);
        const float v_min = field_of(bytes, k_frame_stride, v, 10);
        const float u_max = field_of(bytes, k_frame_stride, v, 11);
        const float v_max = field_of(bytes, k_frame_stride, v, 12);
        if (u_min == 4.5F / 32.0F && u_max == 11.5F / 32.0F && v_min == 2.5F / 16.0F &&
            v_max == 9.5F / 16.0F) {
            middle_found = true;
        }
        if (field_of(bytes, k_frame_stride, v, 0) == 100.0F &&
            field_of(bytes, k_frame_stride, v, 1) == 200.0F) {
            corner_ok = u_min == 0.0F && v_min == 0.0F && u_max == 1.0F && v_max == 1.0F;
        }
    }
    GLINTFX_CHECK(middle_found);
    GLINTFX_CHECK(corner_ok);
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B10: the batch transform reaches the frame. A 90 degree rotation about the origin maps
// the top-left corner (100; 200) to (-200; 100).
GLINTFX_TEST(renderer_2d_impl_nine_patch_the_batch_rotation_reaches_the_frame) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 1.5707963267948966},
        .scale = {.x = 1.0, .y = 1.0},
    });
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(100, 200, 64, 48), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const std::vector<unsigned char> bytes = frame_record();
    bool corner_found = false;
    for (std::size_t v = 0; v < bytes.size() / k_frame_stride; ++v) {
        if (std::fabs(field_of(bytes, k_frame_stride, v, 0) - -200.0F) < 1.0e-3F &&
            std::fabs(field_of(bytes, k_frame_stride, v, 1) - 100.0F) < 1.0e-3F) {
            corner_found = true;
        }
    }
    GLINTFX_CHECK(corner_found);
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 A5(ii): the frame variant is set up with its four uniforms: the viewport is sent, the
// texture unit is 0, the frame is textured, and the stencil discard is the one of a plain draw.
GLINTFX_TEST(renderer_2d_impl_nine_patch_the_frame_variant_sends_its_four_uniforms) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(100, 200, 64, 48), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(card.viewport_program != 0);
    GLINTFX_CHECK(card.viewport_program == card.program_at_draw); // the frame program got it
    GLINTFX_CHECK_EQ(card.texture_unit_uniform, 0);
    GLINTFX_CHECK(!card.textured_at_draw.empty() && card.textured_at_draw.back() == 1);
    GLINTFX_CHECK_EQ(card.stencil_discard_uniform,
                     0); // k_stencil_discard_none, embedded_program.hpp
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B1 (out of memory): an allocator that fails once armed. The renderer is built disarmed;
// the failure comes only in the frame's scratch growth, after begin_frame.
static bool g_fail_growth = false;

static void *failing_reallocate(void *block, std::size_t bytes) noexcept {
    if (g_fail_growth && bytes > 0) {
        return nullptr;
    }
    return glintfx::heap_c::reallocate(block, bytes);
}

static void failing_release(void *block) noexcept { glintfx::heap_c::release(block); }

static renderer_2d_impl *make_with_failing_allocator() {
    gl_function_table table = fake_table();
    table.glDeleteTextures = &f_delete_textures;
    renderer_2d_options options{true, 16};
    options.allocator = glintfx::draw2d::batch_allocator{&failing_reallocate, &failing_release};
    auto created = renderer_2d_impl::create(fake_host(), table, options);
    GLINTFX_CHECK(created.has_value());
    return created.has_value() ? created.value() : nullptr;
}

GLINTFX_TEST(renderer_2d_impl_nine_patch_a_frame_that_cannot_grow_its_scratch_is_dropped) {
    reset();
    deleted_textures.clear();
    g_fail_growth = false;
    renderer_2d_impl *renderer = make_with_failing_allocator();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    g_fail_growth = true;
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(100, 200, 64, 48), k_layer_0);
    g_fail_growth = false;
    const auto report = renderer->finish_frame();
    // The tally reports a frame with a memory drop as out_of_memory (frame_report_tally.cpp).
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_dropped_out_of_memory, std::uint64_t{1});
    GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(frame_record().empty());
    GLINTFX_CHECK(card.draw_counts.empty());
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B2: a refused frame (negative width) adds no vertex and draws nothing.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_refused_frame_adds_no_vertex_and_draws_nothing) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(100, 200, -64, 48), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK(report.value().first_refusal == glintfx::gltfx_draw_2d_refusal::negative_size);
    GLINTFX_CHECK(frame_record().empty());
    GLINTFX_CHECK(card.draw_counts.empty());
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B11: the texture in layer 0 is drawn before the frame in layer 1.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_texture_in_a_lower_layer_is_drawn_before_the_frame) {
    reset();
    deleted_textures.clear();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *common = texture_of(renderer, 77U);
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(100, 200, 64, 48), k_layer_1);
    renderer->draw_texture(common, paint_of(whole()), rect(10, 20, 30, 40), k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(card.texture_at_draw.size(), std::size_t{2});
    GLINTFX_CHECK(card.texture_at_draw.size() == 2 && card.texture_at_draw[0] == 77U);
    GLINTFX_CHECK(card.texture_at_draw.size() == 2 && card.texture_at_draw[1] == 78U);
    glintfx::draw2d::release_texture_object(common);
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 B12: two frames on one texture in one layer make ONE draw of sixty-four vertices.
GLINTFX_TEST(renderer_2d_impl_nine_patch_two_frames_on_one_texture_make_one_draw) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(100, 200, 64, 48), k_layer_0);
    renderer->draw_nine_patch(
        frame, frame_paint(texel(0, 0, 16, 16), base_patch(), glintfx::gltfx_texture_mirror::none),
        rect(200, 200, 64, 48), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().texture_switches, std::uint64_t{1});
    }
    GLINTFX_CHECK_EQ(card.draw_counts.size(), std::size_t{1});
    GLINTFX_CHECK_EQ(frame_record().size(), std::size_t{2} * 8 * 4 * k_frame_stride);
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-2 P-20: a draw_texture() piece, a frame and another draw_texture() piece, all of one
// texture, in the same layer, are three draw calls in that order: a frame never shares a draw
// call with a piece that is not a frame, not even one of the same texture.
GLINTFX_TEST(
    renderer_2d_impl_nine_patch_draw_texture_frame_draw_texture_on_one_texture_are_three_draws) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_sized_of(renderer, 77U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(texture, paint_of(whole()), rect(10, 20, 30, 40), k_layer_0);
    renderer->draw_nine_patch(texture, frame_paint(texel(0, 0, 16, 16), base_patch()),
                              rect(100, 200, 64, 48), k_layer_0);
    renderer->draw_texture(texture, paint_of(whole()), rect(300, 20, 30, 40), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(card.draw_counts.size(), std::size_t{3});
    if (card.draw_counts.size() == 3) {
        GLINTFX_CHECK(card.draw_counts[0] == card.draw_counts[2]);
        GLINTFX_CHECK(card.draw_counts[1] != card.draw_counts[0]);
    }
    GLINTFX_CHECK_EQ(common_record().size(), std::size_t{2} * 4 * k_common_stride);
    GLINTFX_CHECK_EQ(frame_record().size(), std::size_t{8} * 4 * k_frame_stride);
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// N5b-1 GUARD (B1-fixture): a frame sent after a common piece does not erase the common record.
// The mutant that writes the frame into the common buffer (back to one record) must die here.
GLINTFX_TEST(renderer_2d_impl_nine_patch_the_frame_upload_keeps_the_common_record) {
    reset();
    deleted_textures.clear();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *common = texture_of(renderer, 77U);
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(common, paint_of(whole()), rect(10, 20, 30, 40), k_layer_0);
    renderer->draw_nine_patch(frame, frame_paint(texel(0, 0, 16, 16), base_patch()),
                              rect(100, 200, 64, 48), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    const std::vector<unsigned char> common_sent = common_record();
    GLINTFX_CHECK_EQ(common_sent.size(), std::size_t{4 * k_common_stride});
    GLINTFX_CHECK(field_of(common_sent, k_common_stride, 0, 0) == 10.0F);
    GLINTFX_CHECK(!frame_record().empty());
    glintfx::draw2d::release_texture_object(common);
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-2 B3: a texture that is not open (released: the facade hands a null pointer) is
// texture_not_open for the renderer that draws it; a texture still open but of another renderer is
// texture_other_renderer. Both are counted in one frame, in that order.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_released_texture_is_texture_not_open) {
    reset();
    renderer_2d_impl *first = make_with_textures();
    renderer_2d_impl *second = make_with_textures();
    glintfx::texture_2d_impl *held = texture_sized_of(first, 78U, 16U, 16U);
    second->begin_frame(gltfx_frame_2d_desc{});
    second->draw_nine_patch(nullptr, frame_paint(texel(0, 0, 16, 16), base_patch()),
                            rect(100, 200, 64, 48), k_layer_0);
    second->draw_nine_patch(held, frame_paint(texel(0, 0, 16, 16), base_patch()),
                            rect(100, 200, 64, 48), k_layer_0);
    const auto report = second->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{2});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_texture_not_open, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_texture_other_renderer, std::uint64_t{1});
        GLINTFX_CHECK(report.value().first_refusal ==
                      glintfx::gltfx_draw_2d_refusal::texture_not_open);
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK(frame_record().empty());
    GLINTFX_CHECK(card.draw_counts.empty());
    glintfx::draw2d::release_texture_object(held);
    renderer_2d_impl::destroy(first);
    renderer_2d_impl::destroy(second);
}

// N5b-2 B3 (the CTO's decision, D-WP1-0356 (b)): two renderers on the fake GL. A texture of the
// first renderer is released; the facade hands the released texture to the second renderer as a
// null pointer, so the one call is texture_not_open, and the owner is never read.
GLINTFX_TEST(renderer_2d_impl_nine_patch_b3_a_released_texture_of_another_renderer_is_not_open) {
    reset();
    renderer_2d_impl *first = make_with_textures();
    renderer_2d_impl *second = make_with_textures();
    glintfx::texture_2d_impl *released = texture_sized_of(first, 79U, 16U, 16U);
    glintfx::draw2d::release_texture_object(released);
    second->begin_frame(gltfx_frame_2d_desc{});
    second->draw_nine_patch(nullptr, frame_paint(texel(0, 0, 16, 16), base_patch()),
                            rect(100, 200, 64, 48), k_layer_0);
    const auto report = second->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_refused_texture_not_open, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_refused_texture_other_renderer, std::uint64_t{0});
        GLINTFX_CHECK(report.value().first_refusal ==
                      glintfx::gltfx_draw_2d_refusal::texture_not_open);
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK(frame_record().empty());
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(first);
    renderer_2d_impl::destroy(second);
}

// N5b-2 B4 (errata of the CTO, 08/12, 02:30): the position 9 is checked at the four corners of the
// rectangle. With a turn of 45 degrees and a scale of 2e38 (the vertex program's range is about
// 1.70e38 a side), the corners of the unit square are, decided here by hand with c = sqrt(2)/2:
// top_left (0, 0), top_right (1.41e38, 1.41e38), bottom_right (0, 2.83e38), bottom_left
// (-1.41e38, 1.41e38). Only the third one, bottom_right, is out of the range.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_corner_out_of_range_refuses_the_frame) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 0.78539816339744831},
        .scale = {.x = 2.0e38, .y = 2.0e38},
    });
    glintfx::gltfx_nine_patch patch{};
    patch.fill_center = true;
    renderer->draw_nine_patch(frame, frame_paint(texel(0, 0, 16, 16), patch), rect(0, 0, 1, 1),
                              k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_refused_pixel_position_out_of_range,
                         std::uint64_t{1});
        GLINTFX_CHECK(report.value().first_refusal ==
                      glintfx::gltfx_draw_2d_refusal::pixel_position_out_of_range);
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK(frame_record().empty());
    GLINTFX_CHECK(card.draw_counts.empty());
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-2 B5 (the crossing 8/9): 65537 tiles under the same out-of-range transform are refused as
// too_many_vertices, the count decided before the position (N4, cell x89); no tile is generated.
GLINTFX_TEST(renderer_2d_impl_nine_patch_too_many_tiles_with_a_corner_out_of_range_is_too_many) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 1U, 1U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 0.78539816339744831},
        .scale = {.x = 2.0e38, .y = 2.0e38},
    });
    glintfx::gltfx_nine_patch patch{};
    patch.repeat_horizontal = glintfx::gltfx_nine_patch_repeat::space;
    patch.repeat_vertical = glintfx::gltfx_nine_patch_repeat::space;
    patch.fill_center = true;
    renderer->draw_nine_patch(frame, frame_paint(texel(0, 0, 1, 1), patch), rect(0, 0, 1, 65537),
                              k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_refused_too_many_vertices, std::uint64_t{1});
        GLINTFX_CHECK(report.value().first_refusal ==
                      glintfx::gltfx_draw_2d_refusal::too_many_vertices);
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK(frame_record().empty());
    GLINTFX_CHECK(card.draw_counts.empty());
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// N5b-2 B8 (P-16): with fill_center set and the rest at its defaults, the four vertices of the
// middle part carry the nine common fields of draw_texture(), bit for bit, each one matched to a
// DIFFERENT vertex of draw_texture(), and limits 0 and 1 on both axes. The rectangle is fractional,
// so a far edge computed in float does not match the double one. One texture serves both calls.
GLINTFX_TEST(renderer_2d_impl_nine_patch_fill_center_common_fields_equal_draw_texture) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *texture = texture_sized_of(renderer, 77U, 16U, 16U);
    glintfx::gltfx_nine_patch patch{};
    patch.fill_center = true;
    const glintfx::gltfx_rect_world box = rect(26.835, 14.752, 30.253, 14.621);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_texture(texture, paint_of(texel(0, 0, 16, 16)), box, k_layer_0);
    renderer->draw_nine_patch(texture, frame_paint(texel(0, 0, 16, 16), patch), box, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    const std::vector<unsigned char> common_sent = common_record();
    const std::vector<unsigned char> frame_sent = frame_record();
    GLINTFX_CHECK_EQ(common_sent.size(), std::size_t{4 * k_common_stride});
    GLINTFX_CHECK_EQ(frame_sent.size(), std::size_t{4 * k_frame_stride});
    std::array<bool, 4> taken{};
    std::size_t matched = 0;
    for (std::size_t v = 0; v < 4 && frame_sent.size() == 4 * k_frame_stride; ++v) {
        for (std::size_t c = 0; c < 4 && common_sent.size() == 4 * k_common_stride; ++c) {
            if (!taken[c] &&
                std::memcmp(frame_sent.data() + v * k_frame_stride,
                            common_sent.data() + c * k_common_stride, 9 * sizeof(float)) == 0) {
                taken[c] = true;
                ++matched;
                break;
            }
        }
        GLINTFX_CHECK(field_of(frame_sent, k_frame_stride, v, 9) == 0.0F);
        GLINTFX_CHECK(field_of(frame_sent, k_frame_stride, v, 10) == 0.0F);
        GLINTFX_CHECK(field_of(frame_sent, k_frame_stride, v, 11) == 1.0F);
        GLINTFX_CHECK(field_of(frame_sent, k_frame_stride, v, 12) == 1.0F);
    }
    GLINTFX_CHECK_EQ(matched, std::size_t{4});
    glintfx::draw2d::release_texture_object(texture);
    renderer_2d_impl::destroy(renderer);
}

// N5b-2 P-16, the defaults: a frame left at its defaults (cuts at zero, fill_center off) is one
// piece, counted once as drawn, and it sends nothing to the card.
GLINTFX_TEST(renderer_2d_impl_nine_patch_a_frame_left_at_its_defaults_is_drawn_once) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    glintfx::texture_2d_impl *frame = texture_sized_of(renderer, 78U, 16U, 16U);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_nine_patch(frame, frame_paint(texel(0, 0, 16, 16), glintfx::gltfx_nine_patch{}),
                              rect(100, 200, 64, 48), k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK(ends_add_up(report.value()));
    }
    GLINTFX_CHECK(frame_record().empty());
    GLINTFX_CHECK(common_record().empty());
    GLINTFX_CHECK(card.draw_counts.empty());
    glintfx::draw2d::release_texture_object(frame);
    renderer_2d_impl::destroy(renderer);
}

// fill_polygon (P8, D-WP1-0211): one call is one piece, refused whole and counted once, and the
// points are read only during the call. The tests read the report and the vertices the card
// gets.
GLINTFX_TEST(renderer_2d_impl_fill_polygon_triangle_is_one_piece) {
    reset();
    renderer_2d_impl *renderer = make(true);
    const std::vector<glintfx::gltfx_vec2_world> pts{{10, 10}, {50, 10}, {10, 40}};
    const std::vector<std::uint32_t> ends{3};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, ends},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{3});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_fill_polygon_refusals_count_once_and_draw_nothing) {
    reset();
    renderer_2d_impl *renderer = make(true);
    const auto refused = [renderer](const std::vector<glintfx::gltfx_vec2_world> &pts,
                                    const std::vector<std::uint32_t> &ends,
                                    glintfx::gltfx_fill_rule rule) {
        renderer->begin_frame(gltfx_frame_2d_desc{});
        renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, ends}, rule, k_red, k_layer_0);
        return renderer->finish_frame();
    };
    const std::vector<glintfx::gltfx_vec2_world> tri{{10, 10}, {50, 10}, {10, 40}};
    const double nan = std::numeric_limits<double>::quiet_NaN();
    // Rule 2: the last contour end is not the point count.
    const auto ends_bad = refused(tri, {2}, glintfx::gltfx_fill_rule::nonzero);
    GLINTFX_CHECK(ends_bad.has_value());
    GLINTFX_CHECK_EQ(ends_bad.value().pieces_refused_invalid_contour_ends, std::uint64_t{1});
    // Rule 3: a NaN coordinate.
    const auto nan_bad =
        refused({{nan, 0}, {50, 10}, {10, 40}}, {3}, glintfx::gltfx_fill_rule::nonzero);
    GLINTFX_CHECK(nan_bad.has_value());
    GLINTFX_CHECK_EQ(nan_bad.value().pieces_refused_not_a_number, std::uint64_t{1});
    // Rule 4: a rule outside gltfx_fill_rule.
    std::uint8_t raw_rule = 7; // outside gltfx_fill_rule: the bytes are copied, not cast
    glintfx::gltfx_fill_rule bad_rule{};
    std::memcpy(&bad_rule, &raw_rule, sizeof bad_rule);
    const auto rule_bad = refused(tri, {3}, bad_rule);
    GLINTFX_CHECK(rule_bad.has_value());
    GLINTFX_CHECK_EQ(rule_bad.value().pieces_refused_unknown_option, std::uint64_t{1});
    // Rule 5: a coordinate the batch transform turns into a pixel position far out of range.
    const auto pixel_bad =
        refused({{1e308, 0}, {50, 10}, {10, 40}}, {3}, glintfx::gltfx_fill_rule::nonzero);
    GLINTFX_CHECK(pixel_bad.has_value());
    GLINTFX_CHECK_EQ(pixel_bad.value().pieces_refused_pixel_position_out_of_range,
                     std::uint64_t{1});
    GLINTFX_CHECK_EQ(pixel_bad.value().pieces_drawn, std::uint64_t{0});
    // Every refused call above was one piece, counted once.
    GLINTFX_CHECK_EQ(pixel_bad.value().pieces_submitted, std::uint64_t{1});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_fill_polygon_far_point_is_drawn_not_refused) {
    reset();
    renderer_2d_impl *renderer = make(true);
    // A point far outside the surface is not a refusal: its triangle is drawn and covers no
    // pixel.
    const std::vector<glintfx::gltfx_vec2_world> pts{{1e6, 1e6}, {1e6 + 4, 1e6}, {1e6, 1e6 + 4}};
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{3}},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_fill_polygon_applies_the_transform_once) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->begin_batch(glintfx::gltfx_transform{
        .translation = {.x = 5.0, .y = 7.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 2.0, .y = 2.0},
    });
    const std::vector<glintfx::gltfx_vec2_world> pts{{1, 1}, {2, 1}, {1, 2}};
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{3}},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{0});
    // Expected pixel corners: (7,9), (9,9), (7,11). Each sent vertex must be one of them.
    for (std::size_t i = 0; i < 3; ++i) {
        // sent() counts floats of a quad-sized piece: vertex i starts at i *
        // k_floats_per_vertex.
        const double x = sent(0, i * k_floats_per_vertex);
        const double y = sent(0, i * k_floats_per_vertex + 1);
        const bool corner =
            (x == 7.0 && y == 9.0) || (x == 9.0 && y == 9.0) || (x == 7.0 && y == 11.0);
        GLINTFX_CHECK(corner);
    }
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_fill_polygon_reads_its_lists_only_during_the_call) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    // A square with a hole: two contours. The lists are overwritten after the call, without
    // being freed. A path that reads them later draws something else (R11, Emenda 21).
    std::vector<glintfx::gltfx_vec2_world> pts{{0, 0},   {40, 0},  {40, 40}, {0, 40},
                                               {10, 10}, {10, 30}, {30, 30}, {30, 10}};
    std::vector<std::uint32_t> ends{4, 8};
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, ends},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    for (glintfx::gltfx_vec2_world &p : pts) {
        p = glintfx::gltfx_vec2_world{1000.0, 1000.0};
    }
    ends.assign(1, 8);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{1});
    // The square with the hole: n + 2h - 2 = 8 triangles, 24 vertices, as the call gave them.
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{24});
    renderer_2d_impl::destroy(renderer);
}

// Mixed magnitudes in double (1e-300 next to 1e300 and 1e308): the call is refused on rule 5
// and nothing reaches the card (D-WP1-0225, I-7).
GLINTFX_TEST(renderer_2d_impl_fill_polygon_mixed_magnitudes_are_refused_by_rule_5) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const std::vector<glintfx::gltfx_vec2_world> pts{{1e-300, 1e-300}, {1e300, 0.0}, {0.0, 1e308}};
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{3}},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused_pixel_position_out_of_range, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

// The negative twin of the mixed-magnitude case above (Emenda 23, item 8): -1e308 is refused by
// rule 5 exactly as +1e308 is.
GLINTFX_TEST(renderer_2d_impl_fill_polygon_negative_huge_coordinate_is_refused_by_rule_5) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const std::vector<glintfx::gltfx_vec2_world> pts{{1e-300, 1e-300}, {1e300, 0.0}, {0.0, -1e308}};
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{3}},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused_pixel_position_out_of_range, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

// An infinite point (+inf, then -inf) refuses the whole call once, with reason infinite, and
// sends nothing to the card (Emenda 23, item 8).
GLINTFX_TEST(renderer_2d_impl_fill_polygon_plus_infinite_point_is_refused_once) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const double inf = std::numeric_limits<double>::infinity();
    const std::vector<glintfx::gltfx_vec2_world> pts{{0.0, 0.0}, {inf, 0.0}, {0.0, 10.0}};
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{3}},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused_infinite, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_fill_polygon_minus_infinite_point_is_refused_once) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const double inf = std::numeric_limits<double>::infinity();
    const std::vector<glintfx::gltfx_vec2_world> pts{{0.0, 0.0}, {-inf, 0.0}, {0.0, 10.0}};
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{3}},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused_infinite, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(card.draw_counts.empty());
    renderer_2d_impl::destroy(renderer);
}

// An outline of one point and an outline of two points encloses no area (Emenda 23, item 6, the
// leader's decision): alone they draw nothing, are not refused, and the piece is empty; next to
// a square they leave the square painted exactly as it is alone.
GLINTFX_TEST(renderer_2d_impl_fill_polygon_one_and_two_point_outlines_are_not_refused) {
    reset();
    renderer_2d_impl *alone = make(true);
    alone->begin_frame(gltfx_frame_2d_desc{});
    const std::vector<glintfx::gltfx_vec2_world> tiny{{5, 5}, {10, 5}, {10, 9}};
    alone->fill_polygon(glintfx::gltfx_polygon_world{tiny, std::vector<std::uint32_t>{1, 3}},
                        glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto alone_report = alone->finish_frame();
    GLINTFX_CHECK(alone_report.has_value());
    GLINTFX_CHECK_EQ(alone_report.value().pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(alone_report.value().pieces_submitted, std::uint64_t{1});
    GLINTFX_CHECK_EQ(sent_vertex_count(), std::size_t{0});
    GLINTFX_CHECK(card.vertex_bytes.empty());
    renderer_2d_impl::destroy(alone);

    reset();
    const std::vector<glintfx::gltfx_vec2_world> square{{20, 20}, {30, 20}, {30, 30}, {20, 30}};
    renderer_2d_impl *only_square = make(true);
    only_square->begin_frame(gltfx_frame_2d_desc{});
    only_square->fill_polygon(glintfx::gltfx_polygon_world{square, std::vector<std::uint32_t>{4}},
                              glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    GLINTFX_CHECK(only_square->finish_frame().has_value());
    const std::size_t square_vertices = sent_vertex_count();
    const std::vector<unsigned char> square_bytes = card.vertex_bytes;
    GLINTFX_CHECK(!square_bytes.empty());
    renderer_2d_impl::destroy(only_square);

    reset();
    std::vector<glintfx::gltfx_vec2_world> mixed = tiny;
    mixed.insert(mixed.end(), square.begin(), square.end());
    renderer_2d_impl *with_square = make(true);
    with_square->begin_frame(gltfx_frame_2d_desc{});
    with_square->fill_polygon(
        glintfx::gltfx_polygon_world{mixed, std::vector<std::uint32_t>{1, 3, 7}},
        glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto mixed_report = with_square->finish_frame();
    GLINTFX_CHECK(mixed_report.has_value());
    GLINTFX_CHECK_EQ(mixed_report.value().pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(mixed_report.value().pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(sent_vertex_count(), square_vertices);
    GLINTFX_CHECK(card.vertex_bytes == square_bytes);
    renderer_2d_impl::destroy(with_square);
}

// A self-crossing bowtie with fractional coordinates: the crossing is rounded to single
// precision before any decision, so every vertex the card receives is exactly a float
// (D-WP1-0225).
GLINTFX_TEST(renderer_2d_impl_fill_polygon_bowtie_vertices_are_single_precision) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const std::vector<glintfx::gltfx_vec2_world> pts{
        {0.1, 0.2}, {7.3, 4.9}, {7.1, 0.4}, {0.3, 5.1}};
    renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{4}},
                           glintfx::gltfx_fill_rule::even_odd, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    for (std::size_t i = 0; i < sent_vertex_count(); ++i) {
        const double x = sent(0, i * k_floats_per_vertex);
        const double y = sent(0, i * k_floats_per_vertex + 1);
        GLINTFX_CHECK(std::isfinite(x) && std::isfinite(y));
        GLINTFX_CHECK(static_cast<double>(static_cast<float>(x)) == x);
    }
    renderer_2d_impl::destroy(renderer);
}

// The armed allocation of the polygon path (R2D-FILL-POLYGON P8, Emenda 21). The allocator of
// the options counts its calls; the call number fail_at is refused. Every refused round must
// count one piece in pieces_dropped_out_of_memory and draw nothing. The number of armed points
// is the number of allocations of the polygon path for this call; a path that takes a block
// from the default allocator loses a point, and the count changes.
namespace {
std::size_t g_polygon_calls = 0;
std::size_t g_polygon_fail_at = static_cast<std::size_t>(-1);
std::size_t g_live_blocks = 0;

void *counted_polygon_reallocate(void *block, std::size_t bytes) noexcept {
    const std::size_t call = g_polygon_calls++;
    if (call == g_polygon_fail_at) {
        return nullptr;
    }
    void *out = std::realloc(block, bytes);
    if (block == nullptr && out != nullptr) {
        ++g_live_blocks;
    }
    if (block != nullptr && out == nullptr && bytes == 0) {
        --g_live_blocks;
    }
    return out;
}

void counted_polygon_release(void *block) noexcept {
    if (block != nullptr) {
        --g_live_blocks;
    }
    std::free(block);
}
} // namespace

// Emenda 24, item 3 (the leader's choice: accept, with new proof). Each armed round, one
// failure at one allocation point of the call, proves three claims:
//  (i)   the piece is dropped for memory, submitted and not drawn, and nothing reaches the
//  card; (ii)  the round keeps no more counted blocks after finish_frame() than the reference
//  round
//        of the same call with no failure (the piece store's capacity is bounded by the call);
//  (iii) a second frame of the same call with no failure, on the same renderer, ends with the
//        reference's count: the capacity kept is reused and nothing accumulates.
// Once the renderer is destroyed, no counted block is alive (the zero of every round).
GLINTFX_TEST(renderer_2d_impl_fill_polygon_armed_memory_counts_every_point) {
    const std::vector<glintfx::gltfx_vec2_world> pts{{10, 10}, {50, 10}, {10, 40}};
    const auto armed_call = [&pts](renderer_2d_impl *renderer) {
        renderer->fill_polygon(glintfx::gltfx_polygon_world{pts, std::vector<std::uint32_t>{3}},
                               glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    };
    const auto make_counted_renderer = []() -> renderer_2d_impl * {
        auto created = renderer_2d_impl::create(
            fake_host(), fake_table(),
            renderer_2d_options{true, 1,
                                glintfx::draw2d::batch_allocator{&counted_polygon_reallocate,
                                                                 &counted_polygon_release}});
        return created.has_value() ? created.value() : nullptr;
    };

    // The reference: the same call, no failure armed. The blocks it keeps after finish_frame()
    // are the bound of claim (ii) and the count of claim (iii).
    reset();
    g_polygon_calls = 0;
    g_polygon_fail_at = static_cast<std::size_t>(-1);
    g_live_blocks = 0;
    renderer_2d_impl *reference = make_counted_renderer();
    GLINTFX_CHECK(reference != nullptr);
    const std::size_t reference_before = g_live_blocks;
    reference->begin_frame(gltfx_frame_2d_desc{});
    armed_call(reference);
    GLINTFX_CHECK(reference->finish_frame().has_value());
    const std::size_t reference_kept = g_live_blocks - reference_before;
    renderer_2d_impl::destroy(reference);
    GLINTFX_CHECK_EQ(g_live_blocks, std::size_t{0});
    GLINTFX_CHECK(reference_kept > 0);

    std::size_t armed = 0;
    for (std::size_t i = 0;; ++i) {
        reset();
        g_polygon_calls = 0;
        g_polygon_fail_at = static_cast<std::size_t>(-1);
        g_live_blocks = 0;
        renderer_2d_impl *renderer = make_counted_renderer();
        GLINTFX_CHECK(renderer != nullptr);
        const std::size_t live_after_create = g_live_blocks;
        renderer->begin_frame(gltfx_frame_2d_desc{});
        g_polygon_calls = 0;
        g_polygon_fail_at = i;
        armed_call(renderer);
        const bool reached = g_polygon_calls > i;
        g_polygon_fail_at = static_cast<std::size_t>(-1);
        const auto finished = renderer->finish_frame();
        const glintfx::gltfx_frame_2d_report last = renderer->last_frame_report();
        const std::size_t kept = g_live_blocks - live_after_create;
        if (!reached) {
            GLINTFX_CHECK(finished.has_value());
            GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{1});
            renderer_2d_impl::destroy(renderer);
            GLINTFX_CHECK_EQ(g_live_blocks, std::size_t{0});
            break;
        }
        // Claim (i).
        GLINTFX_CHECK(finished.has_error());
        if (finished.has_error()) {
            GLINTFX_CHECK(finished.err().code() == gltfx_err_code::out_of_memory);
        }
        GLINTFX_CHECK_EQ(last.pieces_dropped_out_of_memory, std::uint64_t{1});
        GLINTFX_CHECK_EQ(last.pieces_submitted, std::uint64_t{1});
        GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{0});
        GLINTFX_CHECK(card.draw_counts.empty());
        // Claim (ii).
        GLINTFX_CHECK(kept <= reference_kept);
        // Claim (iii): the second frame reuses what the first one kept, and ends with the
        // reference's count.
        renderer->begin_frame(gltfx_frame_2d_desc{});
        armed_call(renderer);
        GLINTFX_CHECK(renderer->finish_frame().has_value());
        GLINTFX_CHECK_EQ(renderer->last_frame_report().pieces_drawn, std::uint64_t{1});
        GLINTFX_CHECK_EQ(g_live_blocks - live_after_create, reference_kept);
        renderer_2d_impl::destroy(renderer);
        // The zero of every round.
        GLINTFX_CHECK_EQ(g_live_blocks, std::size_t{0});
        ++armed;
    }
    std::println("renderer_2d_impl_test: memoria pontos_armados={} blocos_de_referencia={}", armed,
                 reference_kept);
    GLINTFX_CHECK(armed > 0);
}

// ---- N7b (TDD, sem commit): casos do atlas na moldura, G1 a G5, G11 e G12 do plano ----
using enum glintfx::gltfx_draw_2d_refusal;

// A texture of the atlas size (64 texels, as desc_of(64, 2, 0)): a cell of 16 texels fits in it.
static glintfx::texture_2d_impl *atlas_texture_of(const two_owners &owners) {
    return texture_sized_of(owners.renderer, 80U, 64U, 64U);
}

namespace {
struct atlas_nine_patch_case {
    glintfx::draw2d::atlas_nine_patch_call call{};
    glintfx::gltfx_rect_world where{};
    gltfx_draw_2d_refusal expected = glintfx::gltfx_draw_2d_refusal::none;
};
} // namespace

// Numeros fechados por leitura da fonte:
//   k_frame_315: 7.5 + 300 + 7.5. A moldura de 315 unidades, com cortes de 7.5 e uma regiao de 16
//     texels, deixa o miolo com 1 texel de fonte e 300 unidades de destino. Pelo modo space, a
//     contagem por eixo passa de 256 e o produto satura em 65537 (nine_patch_tiles.cpp:167 e
//     tests/nine_patch_tiles_test.cpp:486, que usa o mesmo miolo de 300 x 300 em space).
//   k_middle_quad: 14. Com a moldura de 64 x 48 e cortes de 4 (ver atlas_call_for_cell), o topo tem
//     dest 56 e tile 8: 1 + 2*ceil((56 - 8) / 16) = 7 ladrilhos (nine_patch_tiles.cpp:47-52 e 98).
//     A esquerda tem dest 40 e tile 8: 1 + 2*ceil((40 - 8) / 16) = 5. Ordem das partes: 0 canto,
//     1 topo (7), 2 canto, 3 esquerda (5), 4 miolo. Antes do miolo: 1 + 7 + 1 + 5 = 14.
//   k_atlas_width: 64, do fixture desc_of(64, 2, 0) de tests/texture_atlas_test.cpp:465 (desc_of e
//     o terceiro argumento, levels, em :284-291; levels 0 nao arredonda a celula).
//   k_margin: 2, o margin_pixels do mesmo fixture.
//   k_cell_x: 20 (ajuste 5, FECHADO por leitura). A celula de 16 texels com margem 2 ocupa
//     16 + 2 * 2 = 20 texels (texture_atlas.hpp:27-35; levels 0, sem arredondamento). O alocador e
//     de prateleiras (include/glintfx/core/atlas_allocator.hpp:15-22): a segunda imagem de mesma
//     altura entra na mesma prateleira, ao lado da primeira. O teste que observa isso e
//     tests/texture_atlas_test.cpp:465-483: com desc_of(64, 2, 0), a primeira de 3 x 3 (celula 7 x
//     7) e a segunda de 3 x 2 ficam com a imagem em x 9 = 7 + 2. Pela mesma regra, a segunda celula
//     de 16 x 16 comeca em x 20 e a imagem em x 22 (= k_cell_x + k_margin). O guarda de G3 (x0 >
//     margem) continua valendo como a prova de que a celula nao esta na origem.
constexpr double k_frame_315 = 315.0;
constexpr std::size_t k_middle_quad = 14;
constexpr double k_atlas_width = 64.0;
constexpr double k_cell_x = 20.0;
constexpr double k_margin = 2.0;

// A patch whose edges and middle repeat, so the four mirrors have something to reflect, and the
// middle makes more than one tile: a piece counted once per tile would show it (G5, ajuste 6).
static glintfx::gltfx_nine_patch repeating_patch() {
    glintfx::gltfx_nine_patch patch = base_patch();
    patch.repeat_horizontal = glintfx::gltfx_nine_patch_repeat::repeat;
    patch.repeat_vertical = glintfx::gltfx_nine_patch_repeat::repeat;
    return patch;
}

// A patch for a frame of k_frame_315 units, which is more than 65536 tiles: the region is 16
// texels, the cuts are 7.5 each, so the middle is 1 texel of source and 300 units of destination,
// and the corners keep their factor of 1. The middle repeats in space, as
// tests/nine_patch_tiles_test.cpp:486.
static glintfx::gltfx_nine_patch tiled_65537() {
    glintfx::gltfx_nine_patch patch{};
    patch.slices = {7.5, 7.5, 7.5, 7.5};
    patch.border_widths = {7.5, 7.5, 7.5, 7.5};
    patch.repeat_horizontal = glintfx::gltfx_nine_patch_repeat::space;
    patch.repeat_vertical = glintfx::gltfx_nine_patch_repeat::space;
    patch.fill_center = true;
    return patch;
}

// A patch with a repeat mode the library does not know: the reason is unknown_option.
static glintfx::gltfx_nine_patch unknown_patch() {
    glintfx::gltfx_nine_patch patch = base_patch();
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    patch.repeat_horizontal = static_cast<glintfx::gltfx_nine_patch_repeat>(200);
    return patch;
}

// The corner of the image and the width of the atlas, in texels: the image sits margin texels in
// from the corner of its cell (texture_atlas.hpp:27-29). The cell is not the first one (ajuste 5),
// so the image is not at the origin.
static double atlas_image_x0() { return k_cell_x + k_margin; }
static double atlas_image_y0() { return k_margin; }
static double atlas_image_width() { return k_atlas_width; }

// The call of one cell of the atlas: the middle runs from a = 4 to b = 12 of the image, with the
// edges repeating, so the limits of the middle tile are the ones G3 computes.
static glintfx::draw2d::atlas_nine_patch_call
atlas_call_for_cell(const glintfx::texture_2d_impl *owner) {
    glintfx::gltfx_nine_patch patch{};
    patch.slices = {4.0, 4.0, 4.0, 4.0};
    patch.border_widths = {4.0, 4.0, 4.0, 4.0};
    patch.repeat_horizontal = glintfx::gltfx_nine_patch_repeat::repeat;
    patch.repeat_vertical = glintfx::gltfx_nine_patch_repeat::repeat;
    patch.fill_center = true;
    const glintfx::gltfx_nine_patch_paint paint =
        frame_paint(texel(atlas_image_x0(), atlas_image_y0(), 16.0, 16.0), patch);
    return {owner, paint, glintfx::gltfx_draw_2d_refusal::none};
}

// The u_min and the u_max of the quad, in the frame record: fields 9 and 11 of the 13 floats of
// each vertex (k_frame_stride, N5a: 9 common fields, then the 4 limits u_min, v_min, u_max, v_max).
static float sent_frame_limit_u_lo(std::size_t quad) {
    return field_of(frame_record(), k_frame_stride, quad * 4, 9);
}
static float sent_frame_limit_u_hi(std::size_t quad) {
    return field_of(frame_record(), k_frame_stride, quad * 4, 11);
}

// The smallest x (field 0) among `count` vertices of the frame record, from vertex `first`: the
// same reading as the min_x of :4283, over a range. Ajuste 8: G11b uses it to place each frame.
static float min_x_of_vertices(std::size_t first, std::size_t count) {
    float low = std::numeric_limits<float>::max();
    for (std::size_t v = first; v < first + count; ++v) {
        low = std::min(low, field_of(frame_record(), k_frame_stride, v, 0));
    }
    return low;
}

// A cor branca do lote. O tipo e gltfx_rgba (k_red de tests/renderer_2d_impl_test.cpp:436).
constexpr gltfx_rgba k_white_tint{1.0F, 1.0F, 1.0F, 1.0F};

// The counter of one refusal reason in the frame report (frame_2d_report.hpp:182-219). Ajuste 1:
// the G1 loops check the counter of the row's own reason, not only first_refusal.
static std::uint64_t refused_by(const glintfx::gltfx_frame_2d_report &report,
                                gltfx_draw_2d_refusal reason) {
    using enum gltfx_draw_2d_refusal;
    switch (reason) {
    case not_a_number:
        return report.pieces_refused_not_a_number;
    case infinite:
        return report.pieces_refused_infinite;
    case negative_size:
        return report.pieces_refused_negative_size;
    case unknown_option:
        return report.pieces_refused_unknown_option;
    case texture_not_open:
        return report.pieces_refused_texture_not_open;
    case texture_other_renderer:
        return report.pieces_refused_texture_other_renderer;
    case region_other_atlas:
        return report.pieces_refused_region_other_atlas;
    case stale_region:
        return report.pieces_refused_stale_region;
    case too_many_vertices:
        return report.pieces_refused_too_many_vertices;
    case pixel_position_out_of_range:
        return report.pieces_refused_pixel_position_out_of_range;
    default:
        return 0;
    }
}

// ---- G1a: um caso por motivo, cada um contado uma vez no contador dele, sem nada enviado ao GL
// ---- Plano G1a. Ordem do texto da N7-0 para a moldura do atlas: dono, recibo, too_many_vertices,
// pixel_position_out_of_range. Ajuste 1: as sete linhas, incluindo o pixel e o too_many sozinhos.
// Cada linha, na ordem da tabela, da um motivo e um so.
static std::array<atlas_nine_patch_case, 7>
atlas_nine_patch_cases(const glintfx::texture_2d_impl *mine,
                       const glintfx::texture_2d_impl *theirs) {
    using enum gltfx_draw_2d_refusal;
    const glintfx::gltfx_nine_patch_paint fine = frame_paint(texel(0, 0, 16, 16), base_patch());
    const glintfx::gltfx_nine_patch_paint tiled = frame_paint(texel(0, 0, 16, 16), tiled_65537());
    return {{
        {{nullptr, fine, stale_region}, rect(100, 200, 64, 48), texture_not_open},
        {{theirs, fine, region_other_atlas}, rect(100, 200, 64, 48), texture_other_renderer},
        {{mine, fine, region_other_atlas}, rect(100, 200, 64, 48), region_other_atlas},
        {{mine, fine, stale_region}, rect(k_far, 0, 1, 1), stale_region},
        {{mine, fine, stale_region}, rect(100, 200, 64, 48), stale_region},
        {{mine, fine, none}, rect(k_far, 0, 1, 1), pixel_position_out_of_range},
        {{mine, tiled, none}, rect(100, 200, k_frame_315, k_frame_315), too_many_vertices},
    }};
}

GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_each_reason_is_counted_once_in_its_counter) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    for (const atlas_nine_patch_case &row : atlas_nine_patch_cases(atlas_mine, owners.theirs)) {
        renderer->begin_frame(gltfx_frame_2d_desc{});
        renderer->draw_atlas_nine_patch(row.call, row.where, k_layer_0);
        const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
        GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{0});
        GLINTFX_CHECK(report.first_refusal == row.expected);
        GLINTFX_CHECK_EQ(refused_by(report, row.expected), std::uint64_t{1});
        GLINTFX_CHECK(ends_add_up(report));
    }
    GLINTFX_CHECK(frame_record().empty());
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G1b: o dono e perguntado antes do recibo (ordem do texto da N7-0) ----
// Plano G1b, mutante (ii). Atlas movido com recibo velho: o motivo tem de ser texture_not_open.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_the_owner_is_asked_before_the_receipt) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch(
        {nullptr, frame_paint(texel(0, 0, 16, 16), base_patch()), stale_region},
        rect(100, 200, 64, 48), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_refused_texture_not_open, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_stale_region, std::uint64_t{0});
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G1c: recibo velho com um canto fora do alcance (a transformacao da p9-canto3) ----
// Plano G1c, mutante (i). O recibo e lido antes do alcance dos cantos: a recusa tem de ser
// stale_region.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_a_stale_corner_refuses_as_stale_region) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch(
        {atlas_mine, frame_paint(texel(0, 0, 16, 16), base_patch()), stale_region},
        rect(k_far, 0, 1, 1), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK(report.first_refusal == glintfx::gltfx_draw_2d_refusal::stale_region);
    GLINTFX_CHECK(frame_record().empty());
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G1d: par recibo x too_many_vertices (D-WP1-0395) ----
// Plano G1d. Recibo velho com a geometria de 65537 ladrilhos: o recibo decide antes (stale_region),
// e a contagem de ladrilhos nao chega a ser feita. Ajuste 2: afirma tambem zero ladrilho enviado.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_a_stale_receipt_makes_no_tile_at_65537) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch(
        {atlas_mine, frame_paint(texel(0, 0, 16, 16), tiled_65537()), stale_region},
        rect(100, 200, k_frame_315, k_frame_315), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK(report.first_refusal == glintfx::gltfx_draw_2d_refusal::stale_region);
    GLINTFX_CHECK_EQ(report.pieces_refused_too_many_vertices, std::uint64_t{0});
    GLINTFX_CHECK(frame_record().empty());
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G1e: unknown_option com recibo velho (mata a ordem do recibo) ----
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_an_unknown_option_wins_over_a_stale_receipt) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch(
        {atlas_mine, frame_paint(texel(0, 0, 16, 16), unknown_patch()), stale_region},
        rect(100, 200, 64, 48), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK(report.first_refusal == glintfx::gltfx_draw_2d_refusal::unknown_option);
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G3: os limites de um ladrilho do atlas, com a imagem (x0 da imagem), nao a celula ----
// Plano G3 e errata D-WP1-0403. Imagem W x H em (x0, y0); parte ladrilhada de a a b. Os limites sao
// ((x0 + a + 0,5) / W ; (x0 + b - 0,5) / W). Ajuste 5: a celula fica fora da origem (k_cell_x =
// 20), com margin_pixels 2, e o guarda abaixo prova que x0 difere da origem.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_the_limits_are_the_image_not_the_cell) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    const double x0 = atlas_image_x0();
    const double width = atlas_image_width();
    const double a = 4.0;
    const double b = 12.0;
    const double expected_lo = (x0 + a + 0.5) / width;
    const double expected_hi = (x0 + b - 0.5) / width;
    GLINTFX_CHECK(x0 > k_margin); // a celula nao esta na origem (D-WP1-0403)
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch(atlas_call_for_cell(atlas_mine), rect(100, 200, 64, 48),
                                    k_layer_0);
    // The limits are read from the card, not from the report.
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK(sent_frame_limit_u_lo(k_middle_quad) == static_cast<float>(expected_lo));
    GLINTFX_CHECK(sent_frame_limit_u_hi(k_middle_quad) == static_cast<float>(expected_hi));
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G5a: uma chamada e uma peca, desenhada ou recusada, conta 1 (ajuste 6: o molde tem
// ladrilhos) ---- Plano G5. repeating_patch faz mais de um ladrilho: uma sabotagem que conte um por
// ladrilho morre aqui.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_one_call_is_one_piece_drawn_or_refused) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch({atlas_mine,
                                     frame_paint(texel(0, 0, 16, 16), repeating_patch()),
                                     glintfx::gltfx_draw_2d_refusal::none},
                                    rect(100, 200, 64, 48), k_layer_0);
    renderer->draw_atlas_nine_patch(
        {atlas_mine, frame_paint(texel(0, 0, 16, 16), repeating_patch()), stale_region},
        rect(100, 200, 64, 48), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_stale_region, std::uint64_t{1});
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G5b: falta de memoria conta 1, sem ladrilho enviado (ajuste 6) ----
// Plano G5, o terceiro caminho da contagem: a moldura nao cabe no rascunho de ladrilhos. O molde e
// renderer_2d_impl_a_piece_dropped_for_lack_of_memory_is_counted_and_is_the_error (:844): o
// alocador de lote nega crescimento a partir do quadro. Com a moldura de repeating_patch recusada
// por falta de memoria, a contagem tem de ser 1 em pieces_dropped_out_of_memory, nenhum ladrilho e
// nenhum desenho. FECHADO por leitura: o scratch_allocator da moldura recebe options.allocator
// (renderer_2d_impl.cpp:50), o mesmo que o alocador negado aqui; ensure_room em
// renderer_2d_impl_nine_patch.cpp:328 falha, e a peca cai em pieces_dropped_out_of_memory.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_a_frame_dropped_for_lack_of_memory_counts_one) {
    reset();
    deny_growth = false;
    gl_function_table table = fake_table();
    table.glDeleteTextures = &f_delete_textures;
    auto created = renderer_2d_impl::create(
        fake_host(), table,
        renderer_2d_options{true, 16,
                            glintfx::draw2d::batch_allocator{&denying_reallocate, &plain_release}});
    GLINTFX_CHECK(created.has_value());
    renderer_2d_impl *renderer = created.value();
    glintfx::texture_2d_impl *mine = texture_sized_of(renderer, 78U, 16U, 16U); // molde de :4514
    renderer->begin_frame(gltfx_frame_2d_desc{});
    deny_growth = true;
    renderer->draw_atlas_nine_patch({mine, frame_paint(texel(0, 0, 16, 16), repeating_patch()),
                                     glintfx::gltfx_draw_2d_refusal::none},
                                    rect(100, 200, 64, 48), k_layer_0);
    const auto report = renderer->finish_frame();
    deny_growth = false;
    GLINTFX_CHECK(report.has_error());
    const glintfx::gltfx_frame_2d_report last = renderer->last_frame_report();
    GLINTFX_CHECK_EQ(last.pieces_dropped_out_of_memory, std::uint64_t{1});
    GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK(frame_record().empty());
    glintfx::draw2d::release_texture_object(mine);
    renderer_2d_impl::destroy(renderer);
}

// ---- G11a: duas molduras de um atlas, seguidas, numa camada: UMA chamada e UMA troca ----
// Plano G11a (PR-10, D-WP1-0399). Molde de renderer_2d_impl_nine_patch_two_frames_on_one_texture
// (:4511).
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_two_frames_share_one_call_and_one_texture_swap) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::gltfx_nine_patch_paint paint = frame_paint(texel(0, 0, 16, 16), base_patch());
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch({atlas_mine, paint, glintfx::gltfx_draw_2d_refusal::none},
                                    rect(100, 200, 64, 48), k_layer_0);
    renderer->draw_atlas_nine_patch({atlas_mine, paint, glintfx::gltfx_draw_2d_refusal::none},
                                    rect(200, 200, 64, 48), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.texture_switches, std::uint64_t{1});
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G11c: duas molduras de DOIS atlas, seguidas: DUAS chamadas e DUAS trocas (ajuste 7) ----
// Plano G11a, sabotagem (ii): a segunda moldura com outra textura no lote. Sem este caso, a
// sabotagem sobrevive, porque G11a usa a mesma textura nas duas molduras.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_two_atlases_make_two_calls_and_two_swaps) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    glintfx::texture_2d_impl *other = texture_sized_of(renderer, 79U, 16U, 16U);
    const glintfx::gltfx_nine_patch_paint paint = frame_paint(texel(0, 0, 16, 16), base_patch());
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch({atlas_mine, paint, glintfx::gltfx_draw_2d_refusal::none},
                                    rect(100, 200, 64, 48), k_layer_0);
    renderer->draw_atlas_nine_patch({other, paint, glintfx::gltfx_draw_2d_refusal::none},
                                    rect(200, 200, 64, 48), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{2});
    GLINTFX_CHECK_EQ(report.texture_switches, std::uint64_t{2});
    glintfx::draw2d::release_texture_object(other);
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G11b: moldura, imagem do atlas, moldura: tres chamadas, nessa ordem (ajuste 8) ----
// Plano G11b (PR-10). A imagem do atlas (draw_atlas_image) nunca divide a chamada com a moldura.
// A ordem: a primeira moldura vem primeiro e a segunda depois da imagem. Os vertices de cada
// moldura ficam no registro da moldura, na ordem de chegada: a primeira ocupa os vertices 0 a 31
// e a segunda os vertices 32 a 63 (8 quadrilateros de 4 vertices, como em :4528). A imagem nao vai
// ao registro da moldura, entao a sua posicao entre as duas se confere pela contagem de chamadas
// do cartao (draw_counts): tres entradas, e a do meio nao e a de uma moldura.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_an_atlas_image_between_splits_the_call) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::gltfx_nine_patch_paint paint = frame_paint(texel(0, 0, 16, 16), base_patch());
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->draw_atlas_nine_patch({atlas_mine, paint, glintfx::gltfx_draw_2d_refusal::none},
                                    rect(100, 200, 64, 48), k_layer_0);
    renderer->draw_atlas_image(
        {atlas_mine, paint_of(whole()), glintfx::gltfx_draw_2d_refusal::none}, rect(300, 200, 1, 1),
        k_layer_0);
    renderer->draw_atlas_nine_patch({atlas_mine, paint, glintfx::gltfx_draw_2d_refusal::none},
                                    rect(400, 200, 64, 48), k_layer_0);
    // The report is read from last_frame_report() below.
    static_cast<void>(renderer->finish_frame());
    const glintfx::gltfx_frame_2d_report report = renderer->last_frame_report();
    // At least two draws, so that the middle one can be read without going past the end of
    // draw_counts. Not an equality: a rotated list still has two draws and must reach the
    // check of the middle draw below.
    GLINTFX_CHECK(card.draw_counts.size() >= 2);
    // The middle draw is the image: one textured quad, two triangles, six indices (a decided
    // fact of the geometry, not read from the code).
    GLINTFX_CHECK_EQ(card.draw_counts[1], 6);
    GLINTFX_CHECK_EQ(report.draw_calls, std::uint64_t{3});
    GLINTFX_CHECK_EQ(min_x_of_vertices(0, 32), 100.0F);  // a primeira moldura
    GLINTFX_CHECK_EQ(min_x_of_vertices(32, 32), 400.0F); // a segunda moldura, depois da imagem
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// ---- G12: texture_not_open x texture_other_renderer cruzado, molde B3
// (renderer_2d_impl_test.cpp:4612) ---- Plano G12. Uma textura do PRIMEIRO desenhador e liberada, e
// a FACHADA entrega o nulo ao segundo. O cruzamento do par e este: a textura e de outro desenhador
// E nao esta aberta, e vence texture_not_open, que vem antes na ordem (D-WP1-0402, §3.4; linha 411
// de auditoria-api-nine-patch.md). O dono nunca e lido. Resultado: texture_not_open 1,
// texture_other_renderer 0.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_a_moved_atlas_is_not_open_for_another_renderer) {
    reset();
    renderer_2d_impl *first = make_with_textures();
    renderer_2d_impl *second = make_with_textures();
    glintfx::texture_2d_impl *released = texture_sized_of(first, 79U, 16U, 16U);
    glintfx::draw2d::release_texture_object(released);
    second->begin_frame(gltfx_frame_2d_desc{});
    second->draw_atlas_nine_patch({nullptr, frame_paint(texel(0, 0, 16, 16), base_patch()),
                                   glintfx::gltfx_draw_2d_refusal::none},
                                  rect(100, 200, 64, 48), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(second);
    GLINTFX_CHECK_EQ(report.pieces_refused_texture_not_open, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_texture_other_renderer, std::uint64_t{0});
    GLINTFX_CHECK(frame_record().empty());
    renderer_2d_impl::destroy(first);
    renderer_2d_impl::destroy(second);
}

// ---- G12b (CASO EXTRA, fora do molde B3): registro retido, dono ainda vivo ----
// Com o quadro de first aberto, release_texture_object so enfileira o registro
// (texture_release.cpp:46-48, texture_release_queue.cpp:12-19). O ponteiro continua valido, com o
// dono de first. Entregue diretamente, sem a fachada, ele recusa texture_other_renderer. Prova a
// ordem do dono, nao o par.
GLINTFX_TEST(
    renderer_2d_impl_atlas_nine_patch_a_held_texture_of_another_renderer_is_other_renderers) {
    reset();
    renderer_2d_impl *first = make_with_textures();
    renderer_2d_impl *second = make_with_textures();
    first->begin_frame(gltfx_frame_2d_desc{});
    glintfx::texture_2d_impl *held = texture_sized_of(first, 79U, 16U, 16U);
    glintfx::draw2d::release_texture_object(
        held); // quadro aberto: o registro fica na fila de first
    second->begin_frame(gltfx_frame_2d_desc{});
    second->draw_atlas_nine_patch({held, frame_paint(texel(0, 0, 16, 16), base_patch()),
                                   glintfx::gltfx_draw_2d_refusal::none},
                                  rect(100, 200, 64, 48), k_layer_0);
    const glintfx::gltfx_frame_2d_report report = report_of_frame(second);
    GLINTFX_CHECK_EQ(report.pieces_refused_texture_other_renderer, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.pieces_refused_texture_not_open, std::uint64_t{0});
    GLINTFX_CHECK(frame_record().empty());
    // Only closing the frames: no result is needed from them.
    static_cast<void>(second->finish_frame());
    static_cast<void>(first->finish_frame());
    renderer_2d_impl::destroy(first);
    renderer_2d_impl::destroy(second);
}

// ---- Pares de vizinhos cruzados (secao "Os pares de vizinhos" da ordem) ----
// Um caso por par. Cada linha tem os dois motivos, e o que vence e o que vem antes na ordem do
// texto da N7-0. Ajuste 3: o par too_many_vertices x pixel_position_out_of_range usa recibo none,
// porque o recibo velho decide antes (stale_region), e o par nao se constroi com recibo velho.
// Ordem da moldura do atlas (N7-0): not_a_number, infinite, negative_size, unknown_option, dono,
// recibo (region_other_atlas, stale_region), too_many_vertices, pixel_position_out_of_range.
// Dos pares, dois nao se cruzam e ficam declarados no relatorio sem caso: region_other_atlas com
// stale_region (o atlas decide ao ler o recibo) e stale_region com too_many_vertices (nenhuma
// chamada produz os dois ao mesmo tempo, pela ordem acima). O par texture_not_open x
// texture_other_renderer tem caso proprio em G12 (molde B3), com o nulo que a fachada entrega.
static std::array<atlas_nine_patch_case, 6>
atlas_nine_patch_pair_cases(const glintfx::texture_2d_impl *mine,
                            const glintfx::texture_2d_impl *theirs) {
    using enum gltfx_draw_2d_refusal;
    const double inf = std::numeric_limits<double>::infinity();
    const glintfx::gltfx_nine_patch_paint fine = frame_paint(texel(0, 0, 16, 16), base_patch());
    const glintfx::gltfx_nine_patch_paint unknown =
        frame_paint(texel(0, 0, 16, 16), unknown_patch());
    const glintfx::gltfx_nine_patch_paint tiled = frame_paint(texel(0, 0, 16, 16), tiled_65537());
    return {{
        // not_a_number x infinite: a NaN left edge and an infinite height; the NaN comes first.
        {{mine, fine, stale_region}, rect(k_nan, 0, 1, inf), not_a_number},
        // infinite x negative_size: an infinite height and a negative width; the infinite comes
        // first.
        {{mine, fine, stale_region}, rect(0, 0, -1, inf), infinite},
        // negative_size x unknown_option: a negative width and an unknown repeat; the size comes
        // first.
        {{mine, unknown, stale_region}, rect(0, 0, -1, 1), negative_size},
        // unknown_option x texture_not_open: no owner and an unknown repeat; the value comes first.
        {{nullptr, unknown, stale_region}, rect(k_far, 0, 1, 1), unknown_option},
        // texture_other_renderer x region_other_atlas: the other renderer's texture and a foreign
        // cell.
        {{theirs, fine, region_other_atlas}, rect(k_far, 0, 1, 1), texture_other_renderer},
        // too_many_vertices x pixel_position_out_of_range: recibo none (ajuste 3), 65537 tiles,
        // past the
        // pixel range. The order of the N7-0 text gives too_many_vertices first.
        {{mine, tiled, none}, rect(1.0, 0, k_frame_315, k_frame_315), too_many_vertices},
    }};
}

// Um caso por par: cada linha, na ordem da tabela acima, da o motivo que vence, contado uma vez.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_the_crossed_neighbours_give_the_first_reason) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    for (const atlas_nine_patch_case &row :
         atlas_nine_patch_pair_cases(atlas_mine, owners.theirs)) {
        renderer->begin_frame(gltfx_frame_2d_desc{});
        renderer->begin_batch(glintfx::gltfx_transform{
            .translation = {.x = 0.0, .y = 0.0},
            .rotation = {.radians = 0.0},
            .scale = {.x = k_far, .y = k_far},
        });
        renderer->draw_atlas_nine_patch(row.call, row.where, k_layer_0);
        const glintfx::gltfx_frame_2d_report report = report_of_frame(renderer);
        GLINTFX_CHECK(report.first_refusal == row.expected);
        GLINTFX_CHECK_EQ(refused_by(report, row.expected), std::uint64_t{1});
        GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{0});
    }
    GLINTFX_CHECK(frame_record().empty());
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// G2, the impl side (the order of the lead): the bytes of an atlas frame are those of
// draw_nine_patch() over the same texture and the same region, for each of the four mirrors, in a
// cell that does not start at the origin, with the edges repeated. The facade hands the region
// (renderer_2d_facade_atlas_test proves that); this proves the frame machine sends the same bytes
// for the same region.
GLINTFX_TEST(renderer_2d_impl_atlas_nine_patch_bytes_equal_draw_nine_patch_over_the_same_region) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    const glintfx::gltfx_nine_patch patch = atlas_call_for_cell(atlas_mine).paint.patch;
    const glintfx::gltfx_texture_mirror mirrors[] = {
        glintfx::gltfx_texture_mirror::none, glintfx::gltfx_texture_mirror::flip_left_right,
        glintfx::gltfx_texture_mirror::flip_top_bottom,
        glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom};
    for (const glintfx::gltfx_texture_mirror mirror : mirrors) {
        glintfx::gltfx_nine_patch_paint paint =
            frame_paint(texel(atlas_image_x0(), atlas_image_y0(), 16.0, 16.0), patch);
        paint.region.mirror = mirror;
        paint.tint = k_white_tint;
        card.sent_by_buffer.clear();
        card.draw_buffers.clear();
        renderer->begin_frame(gltfx_frame_2d_desc{});
        renderer->draw_nine_patch(atlas_mine, paint, rect(100, 200, 64, 48), k_layer_0);
        static_cast<void>(renderer->finish_frame());
        const std::vector<unsigned char> by_draw = frame_record();
        card.sent_by_buffer.clear();
        card.draw_buffers.clear();
        renderer->begin_frame(gltfx_frame_2d_desc{});
        renderer->draw_atlas_nine_patch(
            glintfx::draw2d::atlas_nine_patch_call{atlas_mine, paint,
                                                   glintfx::gltfx_draw_2d_refusal::none},
            rect(100, 200, 64, 48), k_layer_0);
        static_cast<void>(renderer->finish_frame());
        const std::vector<unsigned char> by_atlas = frame_record();
        GLINTFX_CHECK(!by_draw.empty());
        GLINTFX_CHECK(by_atlas == by_draw);
    }
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}

// APP-RUN 2b, criterion 4c (os-app-run-2.md, section 4): the background armed for one step of the
// application. arm_background() paints it at once, before on_render (CTO decision of 15/12/2026): a
// begin_frame() with no clear colour then draws over it without clearing again, a begin_frame()
// with a clear colour replaces it, and settle_background() at present() paints nothing when the
// step's frame already holds the background.
namespace {

constexpr gltfx_rgba k_background{0.2F, 0.4F, 0.6F, 1.0F};

int clears_so_far() {
    int total = 0;
    for (const std::string &call : card.calls) {
        if (call == "clear") {
            ++total;
        }
    }
    return total;
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_background_paints_the_armed_colour_on_a_frame_with_no_clear_color) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    GLINTFX_CHECK_EQ(first_call(), std::string("clear"));
    GLINTFX_CHECK_EQ(card.clear_color[0], 0.2F);
    GLINTFX_CHECK_EQ(card.clear_color[1], 0.4F);
    GLINTFX_CHECK_EQ(card.clear_color[2], 0.6F);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_a_game_clear_color_replaces_it_and_is_the_last) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    renderer->begin_frame(gltfx_frame_2d_desc{gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}});
    GLINTFX_CHECK_EQ(card.clear_color[0], 1.0F);
    GLINTFX_CHECK_EQ(card.clear_color[1], 0.0F);
    static_cast<void>(renderer->finish_frame());
    // The armed colour was painted at arm time and discarded by the game's clear: a second frame
    // without one clears nothing. The total is the arm's clear plus the game's own.
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK_EQ(clears_so_far(), 2);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_a_second_frame_without_clear_color_does_not_clear_again) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    static_cast<void>(renderer->finish_frame());
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    static_cast<void>(renderer->finish_frame());
    // Only the arm's clear: the background is already in the buffer, and the frames draw over it.
    GLINTFX_CHECK_EQ(clears_so_far(), 1);
    GLINTFX_CHECK_EQ(card.clear_color[0], 0.2F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_a_refused_context_discards_the_armed_colour) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    // The context is refused at arm time: nothing is painted there, and the armed colour is kept
    // until a begin_frame() of a refused context discards it.
    context.fail_current = true;
    renderer->arm_background(k_background);
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    static_cast<void>(renderer->finish_frame());
    context.fail_current = false;
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK_EQ(clears_so_far(), 0);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_settle_after_the_arm_paints_nothing_more) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    GLINTFX_CHECK(renderer->settle_background().has_value());
    GLINTFX_CHECK_EQ(clears_so_far(), 1);
    GLINTFX_CHECK_EQ(card.clear_color[2], 0.6F);
    GLINTFX_CHECK_EQ(renderer->last_frame_report().frames_abandoned, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_settle_does_nothing_after_a_frame_the_game_finished) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK(renderer->settle_background().has_value());
    GLINTFX_CHECK_EQ(clears_so_far(), 1);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_settle_never_opens_over_a_frame_begun_in_on_frame) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    // on_frame begins its frame before the background is armed, and leaves it open.
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    renderer->arm_background(k_background);
    GLINTFX_CHECK(renderer->settle_background().has_value());
    GLINTFX_CHECK_EQ(clears_so_far(), 0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().frames_abandoned, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_a_new_step_forgets_the_frame_of_the_last_one) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    static_cast<void>(renderer->finish_frame());
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    GLINTFX_CHECK(renderer->settle_background().has_value());
    GLINTFX_CHECK_EQ(clears_so_far(), 1);
    renderer_2d_impl::destroy(renderer);
}

// APP-RUN 2b, criterion 4c, the decision of the CTO (15/12/2026): the armed colour is painted as
// soon as it is armed, before on_render, so the back buffer already holds it when the game looks.
// After that, a begin_frame() with no clear colour does not clear again, a begin_frame() with a
// clear colour clears with its own, and settle_background() with no frame open does not clear. Red
// before the fix (GL-20).
GLINTFX_TEST(renderer_2d_impl_background_arm_paints_before_any_frame_is_begun) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    GLINTFX_CHECK_EQ(clears_so_far(), 1);
    GLINTFX_CHECK_EQ(card.clear_color[0], 0.2F);
    GLINTFX_CHECK_EQ(card.clear_color[2], 0.6F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_no_clear_color_after_the_arm_does_not_clear_again) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    const int before = clears_so_far();
    renderer->begin_frame(gltfx_frame_2d_desc{std::nullopt});
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK_EQ(clears_so_far() - before, 0);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_a_game_clear_color_after_the_arm_clears_with_its_own) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    const int before = clears_so_far();
    renderer->begin_frame(gltfx_frame_2d_desc{gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}});
    static_cast<void>(renderer->finish_frame());
    GLINTFX_CHECK_EQ(clears_so_far() - before, 1);
    GLINTFX_CHECK_EQ(card.clear_color[0], 1.0F);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_settle_with_no_open_frame_does_not_clear) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    renderer->arm_background(k_background);
    const int before = clears_so_far();
    GLINTFX_CHECK(renderer->settle_background().has_value());
    GLINTFX_CHECK_EQ(clears_so_far() - before, 0);
    renderer_2d_impl::destroy(renderer);
}

GLINTFX_TEST(renderer_2d_impl_background_settle_with_nothing_armed_does_nothing) {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_background_step();
    GLINTFX_CHECK(renderer->settle_background().has_value());
    GLINTFX_CHECK_EQ(clears_so_far(), 0);
    renderer_2d_impl::destroy(renderer);
}

// ---- R2D-CLIP-RECT C3a: the clip in force reaches the card, segment by segment ---------------
namespace {

// The surface of these cases is 100 x 60, and the clip A is x 10..30 and y 5..12: its GL box
// (origin at the bottom) is y = 60 - (5 + 7) = 48.
void start_clipped_frame(renderer_2d_impl *renderer) {
    context.width = 100;
    context.height = 60;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->push_clip(glintfx::gltfx_rect_screen{glintfx::gltfx_vec2_screen{10.0F, 5.0F},
                                                   glintfx::gltfx_vec2_screen{20.0F, 7.0F}});
}

std::size_t count_entries(char kind) {
    std::size_t total = 0;
    for (const auto &entry : card.scissor_log) {
        total += entry.kind == kind ? 1 : 0;
    }
    return total;
}

// Every draw of a clipped frame sees the test on, with the box of A: no piece escapes the clip.
bool every_draw_is_clipped_to_a() {
    for (const auto &entry : card.scissor_log) {
        if (entry.kind == 'W' &&
            !(entry.on && entry.x == 10 && entry.y == 48 && entry.w == 20 && entry.h == 7)) {
            return false;
        }
    }
    return true;
}

// The clip is set again in every segment: a flush leaves GL without the box, so the second
// segment sets its own, and a draw after the flush is clipped as well.
void clip_is_set_again_after_a_flush() {
    reset();
    renderer_2d_impl *renderer = make(true);
    start_clipped_frame(renderer);
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    renderer->flush();
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(count_entries('S'), std::size_t{2});
    GLINTFX_CHECK_EQ(count_entries('W'), std::size_t{2});
    GLINTFX_CHECK(every_draw_is_clipped_to_a());
    GLINTFX_CHECK(!card.scissor_log.empty() && card.scissor_log.back().kind == 'D');
    renderer_2d_impl::destroy(renderer);
}

// Without a push there is no clip: the card sees no scissor call at all (the default path).
void no_clip_means_no_scissor_call() {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(count_entries('S'), std::size_t{0});
    GLINTFX_CHECK_EQ(count_entries('E'), std::size_t{0});
    renderer_2d_impl::destroy(renderer);
}

// A push and its pop with no piece between them change nothing: a piece drawn after the pop is
// not clipped.
void push_and_pop_without_a_piece_leave_no_clip() {
    reset();
    renderer_2d_impl *renderer = make(true);
    start_clipped_frame(renderer);
    renderer->pop_clip();
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK_EQ(count_entries('S'), std::size_t{0});
    renderer_2d_impl::destroy(renderer);
}

// The textures the draw_kind cases hand to the renderer. The renderer draws them but never frees
// them, so the case owns them and releases them after its checks (LSan would count each one).
std::vector<glintfx::texture_2d_impl *> clip_case_textures;

[[nodiscard]] glintfx::texture_2d_impl *clip_case_texture(renderer_2d_impl *renderer, GLuint name) {
    glintfx::texture_2d_impl *texture = texture_of(renderer, name);
    clip_case_textures.push_back(texture);
    return texture;
}

// Each drawing call kind reaches the card under the clip. The report must count one piece drawn,
// so a call that was refused by a check would show as an empty sweep (GL-40), not as a pass.
void draw_kind_under_a_clip_is_clipped(const std::function<void(renderer_2d_impl *)> &draw) {
    reset();
    clip_case_textures.clear();
    renderer_2d_impl *renderer = make_with_textures();
    start_clipped_frame(renderer);
    draw(renderer);
    renderer->flush();
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    }
    GLINTFX_CHECK(count_entries('S') >= 1);
    GLINTFX_CHECK(count_entries('W') >= 1);
    GLINTFX_CHECK(every_draw_is_clipped_to_a());
    for (glintfx::texture_2d_impl *texture : clip_case_textures) {
        glintfx::draw2d::release_texture_object(texture);
    }
    clip_case_textures.clear();
    renderer_2d_impl::destroy(renderer);
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_clip_is_set_again_after_a_flush) {
    clip_is_set_again_after_a_flush();
}
GLINTFX_TEST(renderer_2d_impl_no_clip_means_no_scissor_call) { no_clip_means_no_scissor_call(); }
GLINTFX_TEST(renderer_2d_impl_push_and_pop_without_a_piece_leave_no_clip) {
    push_and_pop_without_a_piece_leave_no_clip();
}
GLINTFX_TEST(renderer_2d_impl_fill_rect_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped(
        [](renderer_2d_impl *r) { r->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0); });
}
GLINTFX_TEST(renderer_2d_impl_fill_quad_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->fill_quad(glintfx::gltfx_quad_world{{0, 0}, {4, 1}, {5, 5}, {0, 4}}, k_red, k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_fill_triangles_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        const std::array<glintfx::gltfx_vertex_2d_world, 3> triangle{
            corner_at(1.0, 2.0), corner_at(3.0, 4.0), corner_at(5.0, 6.0)};
        r->fill_triangles(triangle, k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_fill_indexed_triangles_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        const std::array<glintfx::gltfx_vertex_2d_world, 3> triangle{
            corner_at(1.0, 2.0), corner_at(3.0, 4.0), corner_at(5.0, 6.0)};
        const std::array<std::uint32_t, 3> indices{0, 1, 2};
        r->fill_indexed_triangles(triangle, indices, k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_stroke_line_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->stroke_line(k_line, line_style(4.0, glintfx::gltfx_line_cap::flat), k_red, k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_fill_ellipse_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->fill_ellipse(glintfx::gltfx_ellipse_world{{50.0, 50.0}, 10.0, 10.0, {0.0}}, k_red,
                        k_layer_0);
    });
}

// ---- R2D-CLIP-RECT C3a, the remaining drawing kinds under a clip (GL-40: each must draw one
// piece)
namespace {

std::vector<glintfx::gltfx_vec2_world> triangle_world() {
    return {glintfx::gltfx_vec2_world{0.0, 0.0}, glintfx::gltfx_vec2_world{40.0, 0.0},
            glintfx::gltfx_vec2_world{0.0, 40.0}};
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_fill_polygon_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->fill_polygon(
            glintfx::gltfx_polygon_world{triangle_world(), std::vector<std::uint32_t>{3}},
            glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_draw_texture_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->draw_texture(clip_case_texture(r, 77U), paint_of(whole()), rect(0, 0, 40, 40),
                        k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_draw_texture_quad_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->draw_texture_quad(clip_case_texture(r, 77U), paint_of(whole()),
                             glintfx::gltfx_quad_world{{0, 0}, {40, 0}, {40, 40}, {0, 40}},
                             k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_draw_atlas_image_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        const glintfx::texture_2d_impl *owner = clip_case_texture(r, 77U);
        r->draw_atlas_image({owner, paint_of(whole()), gltfx_draw_2d_refusal::none},
                            rect(0, 0, 40, 40), k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_draw_atlas_quad_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        const glintfx::texture_2d_impl *owner = clip_case_texture(r, 77U);
        r->draw_atlas_quad({owner, paint_of(whole()), gltfx_draw_2d_refusal::none},
                           glintfx::gltfx_quad_world{{0, 0}, {40, 0}, {40, 40}, {0, 40}},
                           k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_draw_nine_patch_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->draw_nine_patch(clip_case_texture(r, 77U), frame_paint(whole(), base_patch()),
                           rect(0, 0, 40, 40), k_layer_0);
    });
}
// The atlas nine-patch needs the atlas geometry of the cell, so it opens the two owners of the
// atlas cases (open_two_owners), as the atlas tests do; the clip and the checks are the same.
GLINTFX_TEST(renderer_2d_impl_draw_atlas_nine_patch_under_a_clip_is_clipped) {
    reset();
    const two_owners owners = open_two_owners();
    glintfx::texture_2d_impl *atlas_mine = atlas_texture_of(owners);
    renderer_2d_impl *renderer = owners.renderer;
    start_clipped_frame(renderer);
    renderer->draw_atlas_nine_patch(atlas_call_for_cell(atlas_mine), rect(0, 0, 40, 40), k_layer_0);
    renderer->flush();
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{1});
    }
    GLINTFX_CHECK(count_entries('S') >= 1);
    GLINTFX_CHECK(count_entries('W') >= 1);
    GLINTFX_CHECK(every_draw_is_clipped_to_a());
    glintfx::draw2d::release_texture_object(atlas_mine);
    close_two_owners(owners);
}
GLINTFX_TEST(renderer_2d_impl_stroke_rect_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->stroke_rect(rect(0, 0, 40, 20),
                       outline_style(4.0, glintfx::gltfx_stroke_align::centered), k_red, k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_stroke_ellipse_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->stroke_ellipse(k_circle, world_stroke(2.0), k_red, k_layer_0);
    });
}
GLINTFX_TEST(renderer_2d_impl_fill_shadow_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped(
        [](renderer_2d_impl *r) { r->fill_shadow(shadow_square(2.0), k_shade, k_layer_0); });
}
GLINTFX_TEST(renderer_2d_impl_draw_shadow_texture_under_a_clip_is_clipped) {
    draw_kind_under_a_clip_is_clipped([](renderer_2d_impl *r) {
        r->draw_shadow_texture(clip_case_texture(r, 77U), paint_of(whole()), shadow_square(2.0),
                               k_layer_0);
    });
}

// The colour clear that begin_frame() makes sits outside the clip: a frame that ended with a clip
// still open leaves the test OFF, so the next clear covers the whole surface.
GLINTFX_TEST(renderer_2d_impl_colour_clear_runs_unscissored_after_an_open_clip) {
    reset();
    renderer_2d_impl *renderer = make_with_textures();
    start_clipped_frame(renderer);
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value()); // the clip is still open here
    card.scissor_log.clear();
    renderer->begin_frame(gltfx_frame_2d_desc{});
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    std::size_t clears = 0;
    for (const auto &entry : card.scissor_log) {
        if (entry.kind == 'C') {
            ++clears;
            GLINTFX_CHECK(!entry.on);
        }
    }
    GLINTFX_CHECK_EQ(clears, std::size_t{1});
    renderer_2d_impl::destroy(renderer);
}

// ---- R2D-CLIP-RECT Q2 (leader decision 2: the clip stays in pixels of the surface) -----------
namespace {

// The clip of the Q2 cases: x 10..30 and y 5..12 of a 100 x 60 surface, so its GL box is
// y = 60 - (5 + 7) = 48, as in start_clipped_frame. Every scissor box and every draw under it
// must carry exactly these numbers, whatever batch transform is in force.
glintfx::gltfx_rect_screen q2_clip_rect() {
    return glintfx::gltfx_rect_screen{glintfx::gltfx_vec2_screen{10.0F, 5.0F},
                                      glintfx::gltfx_vec2_screen{20.0F, 7.0F}};
}

// The box is set (glScissor) before the test is switched on (glEnable), so an 'S' entry carries
// on == false by construction: only its box is compared. Each draw ('W') must see the test on.
bool every_scissor_and_draw_is_q2_clip() {
    for (const auto &entry : card.scissor_log) {
        const bool box_is_clip = entry.x == 10 && entry.y == 48 && entry.w == 20 && entry.h == 7;
        if (entry.kind == 'S' && !box_is_clip) {
            return false;
        }
        if (entry.kind == 'W' && !(entry.on && box_is_clip)) {
            return false;
        }
    }
    return true;
}

// One piece under a transform, with the clip pushed before the transform or after it. The clip
// is a fact of the surface: the transform moves the piece and never the box the card receives.
void clip_box_ignores_the_batch_transform(const glintfx::gltfx_transform &transform,
                                          bool transform_first) {
    reset();
    renderer_2d_impl *renderer = make(true);
    context.width = 100;
    context.height = 60;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    if (transform_first) {
        renderer->begin_batch(transform);
        renderer->push_clip(q2_clip_rect());
    } else {
        renderer->push_clip(q2_clip_rect());
        renderer->begin_batch(transform);
    }
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    GLINTFX_CHECK(renderer->finish_frame().has_value());
    GLINTFX_CHECK(count_entries('W') > 0);
    GLINTFX_CHECK(every_scissor_and_draw_is_q2_clip());
    renderer_2d_impl::destroy(renderer);
}

glintfx::gltfx_transform q2_translation() {
    return glintfx::gltfx_transform{
        .translation = {.x = 50.0, .y = 20.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 1.0, .y = 1.0},
    };
}

glintfx::gltfx_transform q2_zoom() {
    return glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 0.0},
        .scale = {.x = 3.0, .y = 3.0},
    };
}

glintfx::gltfx_transform q2_rotation() {
    return glintfx::gltfx_transform{
        .translation = {.x = 0.0, .y = 0.0},
        .rotation = {.radians = 0.6},
        .scale = {.x = 1.0, .y = 1.0},
    };
}

} // namespace

// Decision Q2: a translation, a zoom and a rotation set AFTER the push do not move the clip box.
GLINTFX_TEST(renderer_2d_impl_q2_translation_after_the_clip_does_not_move_it) {
    clip_box_ignores_the_batch_transform(q2_translation(), false);
}
GLINTFX_TEST(renderer_2d_impl_q2_zoom_after_the_clip_does_not_move_it) {
    clip_box_ignores_the_batch_transform(q2_zoom(), false);
}
GLINTFX_TEST(renderer_2d_impl_q2_rotation_after_the_clip_does_not_move_it) {
    clip_box_ignores_the_batch_transform(q2_rotation(), false);
}

// The same three transforms set BEFORE the push: the order of the two calls changes nothing.
GLINTFX_TEST(renderer_2d_impl_q2_translation_before_the_clip_does_not_move_it) {
    clip_box_ignores_the_batch_transform(q2_translation(), true);
}
GLINTFX_TEST(renderer_2d_impl_q2_zoom_before_the_clip_does_not_move_it) {
    clip_box_ignores_the_batch_transform(q2_zoom(), true);
}
GLINTFX_TEST(renderer_2d_impl_q2_rotation_before_the_clip_does_not_move_it) {
    clip_box_ignores_the_batch_transform(q2_rotation(), true);
}

// ---- R2D-CLIP-RECT C3b: the clip calls of a frame reach the report, one count per call ---------
namespace {

glintfx::gltfx_rect_screen screen_rect(float x, float y, float w, float h) {
    return glintfx::gltfx_rect_screen{glintfx::gltfx_vec2_screen{x, y},
                                      glintfx::gltfx_vec2_screen{w, h}};
}

// A refused push (negative width), a pop of that push, and a pop with nothing to undo: two calls,
// the first named invalid_value. The refused push is not counted again when popped.
void refused_clip_calls_reach_the_report() {
    reset();
    renderer_2d_impl *renderer = make(true);
    context.width = 100;
    context.height = 60;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->push_clip(screen_rect(0.0F, 0.0F, -1.0F, 5.0F));
    renderer->pop_clip();
    renderer->pop_clip();
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().clip_calls_refused, std::uint64_t{2});
        GLINTFX_CHECK_EQ(static_cast<int>(report.value().first_clip_refusal),
                         static_cast<int>(glintfx::gltfx_clip_refusal::invalid_value));
    }
    renderer_2d_impl::destroy(renderer);
}

// A clip call made with no frame open is counted in the NEXT report, and it names the first.
void clip_call_outside_a_frame_reaches_the_next_report() {
    reset();
    renderer_2d_impl *renderer = make(true);
    renderer->pop_clip();
    renderer->push_clip(screen_rect(0.0F, 0.0F, 10.0F, 10.0F));
    context.width = 100;
    context.height = 60;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().clip_calls_refused, std::uint64_t{2});
        GLINTFX_CHECK_EQ(static_cast<int>(report.value().first_clip_refusal),
                         static_cast<int>(glintfx::gltfx_clip_refusal::outside_frame));
    }
    renderer_2d_impl::destroy(renderer);
}

// A push still open at finish_frame() is counted once, as left_open; a balanced frame counts none.
void a_push_left_open_is_counted_at_the_close() {
    reset();
    renderer_2d_impl *renderer = make(true);
    context.width = 100;
    context.height = 60;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->push_clip(screen_rect(0.0F, 0.0F, 50.0F, 50.0F));
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().clip_calls_refused, std::uint64_t{1});
        GLINTFX_CHECK_EQ(static_cast<int>(report.value().first_clip_refusal),
                         static_cast<int>(glintfx::gltfx_clip_refusal::left_open));
    }
    renderer_2d_impl::destroy(renderer);
}

// No table limit, through the report (R2D-CLIP-RECT D1): 2000 distinct clips, one piece each, all
// drawn. Nothing is refused and nothing is dropped; the report counts 2003 submitted pieces. Then
// A and B are pushed in turn, both closed before the finish, and the report keeps no refusal.
void two_thousand_clips_are_all_drawn_and_none_refused_in_the_report() {
    reset();
    renderer_2d_impl *renderer = make(true);
    context.width = 100;
    context.height = 60;
    renderer->begin_frame(gltfx_frame_2d_desc{});
    for (std::uint32_t i = 0; i < 2000; ++i) {
        const std::uint32_t column_index = i % 50U;
        const std::uint32_t row_index = i / 50U;
        renderer->push_clip(screen_rect(static_cast<float>(column_index),
                                        static_cast<float>(row_index), 1.0F, 1.0F));
        renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
        renderer->pop_clip();
    }
    renderer->push_clip(screen_rect(0.0F, 0.0F, 7.0F, 7.0F)); // A
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->push_clip(screen_rect(0.0F, 0.0F, 8.0F, 8.0F)); // B
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0);
    renderer->pop_clip();
    renderer->fill_rect(rect(0, 0, 1, 1), k_red, k_layer_0); // under A again
    renderer->pop_clip(); // A: closed, so no push is left open at the finish
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().pieces_submitted, std::uint64_t{2003});
        GLINTFX_CHECK_EQ(report.value().pieces_dropped_out_of_memory, std::uint64_t{0});
        GLINTFX_CHECK_EQ(report.value().clip_calls_refused, std::uint64_t{0});
    }
    renderer_2d_impl::destroy(renderer);
}

// R2D-CLIP-SHAPE F3: the renderer owns ONE clip_block uniform buffer. build() uploads it once,
// through the clip program; the clip frame program only binds the block index to point 0. Both
// variants bind the block, and destroy() deletes the buffer.
void one_clip_block_buffer_is_shared_by_both_variants() {
    reset();
    renderer_2d_impl *renderer = make(false);
    GLINTFX_CHECK(renderer != nullptr);
    if (renderer == nullptr) {
        return;
    }
    GLINTFX_CHECK_EQ(card.clip_block_bindings, 2);
    GLINTFX_CHECK_EQ(card.uniform_uploads, 1);
    renderer_2d_impl::destroy(renderer);
    GLINTFX_CHECK_EQ(card.uniform_buffers_deleted, 1);
}

// R2D-CLIP-SHAPE F4-1: a rounded shape, four corners of radius 5 on a 40 x 40 box at the origin.
glintfx::draw2d::clip_shape rounded_clip_shape() {
    glintfx::draw2d::clip_shape shape;
    shape.x = 0.0;
    shape.y = 0.0;
    shape.w = 40.0;
    shape.h = 40.0;
    const glintfx::draw2d::clip_shape_radius corner{5.0, 5.0};
    shape.corners = {corner, corner, corner, corner};
    return shape;
}

// The internal push of a shape (F4-1) counts a NaN as invalid_value, once, and pushes the empty
// clip; a valid shape adds one chain, uploaded once at the close of the frame.
void a_shape_push_is_refused_when_not_a_number_and_uploaded_when_valid() {
    reset();
    renderer_2d_impl *renderer = make(true);
    GLINTFX_CHECK(renderer != nullptr);
    if (renderer == nullptr) {
        return;
    }
    renderer->begin_frame(gltfx_frame_2d_desc{});
    glintfx::draw2d::clip_shape bad = rounded_clip_shape();
    bad.w = std::numeric_limits<double>::quiet_NaN();
    renderer->push_clip_shape(bad);
    renderer->pop_clip();
    renderer->push_clip_shape(rounded_clip_shape());
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    renderer->pop_clip();
    const int uploads_before = card.uniform_uploads;
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    if (report.has_value()) {
        GLINTFX_CHECK_EQ(report.value().clip_calls_refused, std::uint64_t{1});
        GLINTFX_CHECK(static_cast<int>(report.value().first_clip_refusal) ==
                      static_cast<int>(glintfx::gltfx_clip_refusal::invalid_value));
    }
    GLINTFX_CHECK_EQ(card.uniform_uploads, uploads_before + 1);
    GLINTFX_CHECK(card.uniform_range_binds >= 1);
    renderer_2d_impl::destroy(renderer);
}

// R2D-CLIP-SHAPE F4-1, the tally path: a card that refuses the shape data sends nothing of its
// segment. The shaped piece and the unshaped piece of the same flush are not drawn: no draw call,
// both count in pieces_dropped_graphics_failure, and finish_frame() says out_of_memory with the
// card's own code (promise of frame_2d_report.hpp, decision of the CTO of 26/12).
void a_refused_shape_upload_draws_none_of_its_flush() {
    reset();
    renderer_2d_impl *renderer = make(true);
    GLINTFX_CHECK(renderer != nullptr);
    if (renderer == nullptr) {
        return;
    }
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_rect(rect(0, 0, 40, 40), k_red, k_layer_0);
    renderer->push_clip_shape(rounded_clip_shape());
    renderer->fill_rect(rect(0, 0, 40, 40), k_blue, k_layer_0);
    renderer->pop_clip();
    card.refuse_uniform_upload = true;
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_error());
    if (report.has_error()) {
        GLINTFX_CHECK(report.err().code() == gltfx_err_code::out_of_memory);
        GLINTFX_CHECK_EQ(report.err().os_error_code(), std::int64_t{k_out_of_memory});
    }
    const auto last = renderer->last_frame_report();
    GLINTFX_CHECK(card.draw_counts.empty());
    GLINTFX_CHECK_EQ(last.draw_calls, std::uint64_t{0});
    GLINTFX_CHECK_EQ(last.pieces_drawn, std::uint64_t{0});
    GLINTFX_CHECK_EQ(last.pieces_dropped_graphics_failure, std::uint64_t{2});
    GLINTFX_CHECK(ends_add_up(last));
    renderer_2d_impl::destroy(renderer);
}

} // namespace

GLINTFX_TEST(renderer_2d_impl_clip_two_thousand_clips_all_drawn) {
    two_thousand_clips_are_all_drawn_and_none_refused_in_the_report();
}
GLINTFX_TEST(renderer_2d_impl_clip_refused_calls_reach_the_report) {
    refused_clip_calls_reach_the_report();
}
GLINTFX_TEST(renderer_2d_impl_clip_call_outside_a_frame_reaches_the_next_report) {
    clip_call_outside_a_frame_reaches_the_next_report();
}
GLINTFX_TEST(renderer_2d_impl_clip_a_push_left_open_is_counted_once) {
    a_push_left_open_is_counted_at_the_close();
}
GLINTFX_TEST(renderer_2d_impl_clip_block_one_buffer_shared_by_both_variants) {
    one_clip_block_buffer_is_shared_by_both_variants();
}
GLINTFX_TEST(renderer_2d_impl_clip_shape_push_refused_when_nan_and_uploaded_when_valid) {
    a_shape_push_is_refused_when_not_a_number_and_uploaded_when_valid();
}
GLINTFX_TEST(renderer_2d_impl_clip_shape_refused_upload_draws_none_of_its_flush) {
    a_refused_shape_upload_draws_none_of_its_flush();
}
