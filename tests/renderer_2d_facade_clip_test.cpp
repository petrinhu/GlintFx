// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "draw2d/gl_load_refusal.hpp"
#include "draw2d/renderer_2d_impl.hpp"
#include "gl_functions.hpp"
#include "platform/gl/gl_context_access.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// renderer_2d_facade_clip_test.cpp - R2D-CLIP-RECT C3b: the clip calls of the PUBLIC handle
// gltfx_renderer_2d reach the frame machine and its report, with no window and no GL.
//
// Unlike renderer_2d_facade_refusal_test (a link seam that fakes the frame machine), this target
// compiles the REAL renderer_2d_impl (every source renderer_2d_impl_test compiles) and the real
// facade files renderer_2d_facade.cpp and renderer_2d_facade_clip.cpp. Only the context chain
// (display -> window -> context), the loader of GL functions and the interior of the context are
// fakes. The GL functions the frame machine calls are the table of FAKE functions of
// renderer_2d_impl_test, copied here (that file stays as it is).
//
// A DECLARED DOWNGRADE (GODS_LAWS.md GL-09): no window and no real driver. The clip refusal on a
// real card is the parity cell of draw2d_clip_parity_test.

// The fakes of the GL functions: the table of renderer_2d_impl_test, copied as it is.
using glintfx::gltfx_frame_2d_desc;
using glintfx::gltfx_rgba;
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
    int range_binds = 0; // R2D-CLIP-SHAPE F4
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
void GLINTFX_GL_APIENTRY f_delete_many(GLsizei n, const GLuint *) {
    GLINTFX_COUNT();
    card.objects_deleted += n;
}
void GLINTFX_GL_APIENTRY f_bind_buffer(GLenum target, GLuint id) {
    GLINTFX_COUNT();
    if (target == k_array_buffer) {
        card.bound_array_buffer = id;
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
void GLINTFX_GL_APIENTRY f_buffer_data(GLenum, GLsizeiptr, const void *, GLenum) {
    GLINTFX_COUNT();
}
void GLINTFX_GL_APIENTRY f_sub_data(GLenum target, GLintptr, GLsizeiptr size, const void *data) {
    GLINTFX_COUNT();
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
// R2D-CLIP-SHAPE F3: every program of the fake has its clip block at index 0.
GLuint GLINTFX_GL_APIENTRY f_uniform_block_index(GLuint, const GLchar *) {
    GLINTFX_COUNT();
    return 0;
}
void GLINTFX_GL_APIENTRY f_uniform_block_binding(GLuint, GLuint, GLuint) { GLINTFX_COUNT(); }
// R2D-CLIP-SHAPE F4: one call per run of pieces drawn under a chain of shapes.
void GLINTFX_GL_APIENTRY f_bind_buffer_range(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr) {
    GLINTFX_COUNT();
    ++card.range_binds;
}
void GLINTFX_GL_APIENTRY f_bind_buffer_base(GLenum, GLuint, GLuint) { GLINTFX_COUNT(); }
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
} // namespace

// The chain that builds the inputs of open(). Each handle has a null interior, which is safe
// because the frame machine never reads the context: it reaches the GL functions through the table
// below.
namespace glintfx {

gltfx_rslt<gltfx_display> gltfx_display::open() noexcept {
    return gltfx_rslt<gltfx_display>::ok(gltfx_display(nullptr));
}
gltfx_display::gltfx_display(gltfx_display &&other) noexcept : m_impl(other.m_impl) {}
gltfx_display &gltfx_display::operator=(gltfx_display &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_display::~gltfx_display() {}

gltfx_rslt<gltfx_window> gltfx_window::open(gltfx_display &, const gltfx_window_desc &) noexcept {
    return gltfx_rslt<gltfx_window>::ok(gltfx_window(nullptr));
}
gltfx_window::gltfx_window(gltfx_window &&other) noexcept : m_impl(other.m_impl) {}
gltfx_window &gltfx_window::operator=(gltfx_window &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_window::~gltfx_window() {}

gltfx_rslt<gltfx_gl_context> gltfx_gl_context::open(gltfx_window &,
                                                    const gltfx_gl_context_desc &) noexcept {
    return gltfx_rslt<gltfx_gl_context>::ok(gltfx_gl_context(nullptr));
}
gltfx_gl_context::gltfx_gl_context(gltfx_gl_context &&other) noexcept : m_impl(other.m_impl) {}
gltfx_gl_context &gltfx_gl_context::operator=(gltfx_gl_context &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_gl_context::~gltfx_gl_context() {}

bool gltfx_gl_context::is_open() const noexcept { return true; }

gltfx_rslt<std::int64_t> gltfx_gl_context::option(gltfx_gfx_option) const noexcept {
    return gltfx_rslt<std::int64_t>::ok(0);
}

gl_context_impl *gl_context_internal_access::get(gltfx_gl_context &) noexcept { return nullptr; }

gltfx_rslt<void> gl_context_interior_make_current(void *) noexcept {
    return gltfx_rslt<void>::ok();
}

std::pair<std::uint32_t, std::uint32_t> gl_context_interior_surface_size(const void *) noexcept {
    return {context.width, context.height};
}

void *gl_context_interior_resolve(void *, const char *) noexcept { return nullptr; }

namespace render {

gltfx_rslt<gl_function_table> load_gl_functions(gl_context_proc_address_fn, void *) noexcept {
    return gltfx_rslt<gl_function_table>::ok(fake_table());
}

} // namespace render

namespace draw2d {

gltfx_err gl_load_refusal(const gltfx_err &loader_error) noexcept { return loader_error; }

} // namespace draw2d

} // namespace glintfx

using glintfx::gltfx_angle;
using glintfx::gltfx_clip_corners;
using glintfx::gltfx_clip_edge;
using glintfx::gltfx_clip_radius;
using glintfx::gltfx_clip_refusal;
using glintfx::gltfx_clip_shape;
using glintfx::gltfx_display;
using glintfx::gltfx_frame_2d_desc;
using glintfx::gltfx_frame_2d_report;
using glintfx::gltfx_gl_context;
using glintfx::gltfx_gl_context_desc;
using glintfx::gltfx_rect_screen;
using glintfx::gltfx_renderer_2d;
using glintfx::gltfx_renderer_2d_desc;
using glintfx::gltfx_rslt;
using glintfx::gltfx_vec2_screen;
using glintfx::gltfx_window;
using glintfx::gltfx_window_desc;

namespace {

// The public chain: display -> window -> context through the fakes above, then the facade's open().
gltfx_rslt<gltfx_renderer_2d> open_renderer() {
    gltfx_rslt<gltfx_display> display = gltfx_display::open();
    gltfx_rslt<gltfx_window> window = gltfx_window::open(display.value(), gltfx_window_desc{});
    gltfx_rslt<gltfx_gl_context> gl_context =
        gltfx_gl_context::open(window.value(), gltfx_gl_context_desc{});
    gltfx_renderer_2d_desc desc{};
    desc.curve_max_error_pixels = 0.5;
    return gltfx_renderer_2d::open(gl_context.value(), desc);
}

} // namespace

// A refused push (negative width) and two pops, called through the public handle, reach the report
// of the frame: two refused clip calls, the first named invalid_value. The pop of the refused push
// is counted with it, as the impl twin refused_clip_calls_reach_the_report says.
GLINTFX_TEST(renderer_2d_facade_clip_refused_push_and_pops_reach_the_report_through_the_handle) {
    // arrange
    reset();
    context.width = 100;
    context.height = 60;
    gltfx_rslt<gltfx_renderer_2d> made = open_renderer();
    GLINTFX_CHECK(!made.has_error());
    if (made.has_error()) {
        return;
    }
    gltfx_renderer_2d &renderer = made.value();

    // act
    renderer.begin_frame(gltfx_frame_2d_desc{});
    renderer.push_clip_rect(
        gltfx_rect_screen{gltfx_vec2_screen{0.0F, 0.0F}, gltfx_vec2_screen{-1.0F, 5.0F}});
    renderer.pop_clip();
    renderer.pop_clip();
    const gltfx_rslt<gltfx_frame_2d_report> finished = renderer.finish_frame();

    // assert
    GLINTFX_CHECK(!finished.has_error());
    const gltfx_frame_2d_report report = renderer.last_frame_report();
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{2});
    GLINTFX_CHECK_EQ(static_cast<int>(report.first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::invalid_value));
}

namespace {

// A 40 x 30 shape at (10, 10) with the same circular radius on the four corners.
gltfx_clip_shape rounded_shape(float radius, gltfx_clip_edge edge) {
    const gltfx_clip_radius corner{radius, radius};
    return gltfx_clip_shape{
        gltfx_rect_screen{gltfx_vec2_screen{10.0F, 10.0F}, gltfx_vec2_screen{40.0F, 30.0F}},
        gltfx_clip_corners{corner, corner, corner, corner}, gltfx_angle{0.0}, edge};
}

// One frame on a 100 x 60 surface: one push of `shape`, one piece, one pop.
gltfx_frame_2d_report frame_under_shape(gltfx_renderer_2d &renderer,
                                        const gltfx_clip_shape &shape) {
    renderer.begin_frame(gltfx_frame_2d_desc{});
    renderer.push_clip_shape(shape);
    renderer.fill_quad(
        glintfx::gltfx_quad_world{{0.0, 0.0}, {90.0, 0.0}, {90.0, 50.0}, {0.0, 50.0}},
        glintfx::gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F});
    renderer.pop_clip();
    GLINTFX_CHECK(!renderer.finish_frame().has_error());
    return renderer.last_frame_report();
}

gltfx_rslt<gltfx_renderer_2d> open_small_renderer() {
    reset();
    context.width = 100;
    context.height = 60;
    return open_renderer();
}

} // namespace

GLINTFX_TEST(renderer_2d_facade_clip_shape_draws_under_its_chain) {
    gltfx_rslt<gltfx_renderer_2d> made = open_small_renderer();
    GLINTFX_CHECK(!made.has_error());
    const gltfx_frame_2d_report report =
        frame_under_shape(made.value(), rounded_shape(8.0F, gltfx_clip_edge::smooth));
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(report.pieces_drawn, std::uint64_t{1});
    GLINTFX_CHECK_EQ(card.range_binds, 1);
}

GLINTFX_TEST(renderer_2d_facade_clip_shape_with_a_nan_radius_is_refused_once) {
    gltfx_rslt<gltfx_renderer_2d> made = open_small_renderer();
    GLINTFX_CHECK(!made.has_error());
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const gltfx_frame_2d_report report =
        frame_under_shape(made.value(), rounded_shape(nan, gltfx_clip_edge::smooth));
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(static_cast<int>(report.first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::invalid_value));
    GLINTFX_CHECK_EQ(card.range_binds, 0);
}

// Leader, 25/12/2026: a radius too large to be computed exactly on the card is refused, and the
// game is told "invalid value" at once.
GLINTFX_TEST(renderer_2d_facade_clip_shape_with_an_unreducible_radius_is_refused_once) {
    gltfx_rslt<gltfx_renderer_2d> made = open_small_renderer();
    GLINTFX_CHECK(!made.has_error());
    gltfx_clip_shape shape = rounded_shape(8.0F, gltfx_clip_edge::smooth);
    shape.rect.size = gltfx_vec2_screen{4.0e6F, 30.0F};
    shape.corners.top_left = gltfx_clip_radius{1.0e6F, 10.0F};
    const gltfx_frame_2d_report report = frame_under_shape(made.value(), shape);
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(static_cast<int>(report.first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::invalid_value));
    GLINTFX_CHECK_EQ(card.range_binds, 0);
}

// Zero width is an empty clip, not a refusal: no scissor box with pixels, no shape for the card.
GLINTFX_TEST(renderer_2d_facade_clip_shape_of_zero_width_is_the_empty_clip) {
    gltfx_rslt<gltfx_renderer_2d> made = open_small_renderer();
    GLINTFX_CHECK(!made.has_error());
    gltfx_clip_shape shape = rounded_shape(8.0F, gltfx_clip_edge::smooth);
    shape.rect.size.x = 0.0F;
    const gltfx_frame_2d_report report = frame_under_shape(made.value(), shape);
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(card.range_binds, 0);
    int draws_with_pixels = 0;
    for (const auto &entry : card.scissor_log) {
        draws_with_pixels += entry.kind == 'W' && (!entry.on || entry.w * entry.h != 0) ? 1 : 0;
    }
    GLINTFX_CHECK_EQ(draws_with_pixels, 0);
}

GLINTFX_TEST(renderer_2d_facade_clip_shape_outside_a_frame_counts_in_the_next_report) {
    gltfx_rslt<gltfx_renderer_2d> made = open_small_renderer();
    GLINTFX_CHECK(!made.has_error());
    made.value().push_clip_shape(rounded_shape(8.0F, gltfx_clip_edge::smooth));
    made.value().begin_frame(gltfx_frame_2d_desc{});
    GLINTFX_CHECK(!made.value().finish_frame().has_error());
    const gltfx_frame_2d_report report = made.value().last_frame_report();
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(static_cast<int>(report.first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::outside_frame));
}

// Rectangles and shapes share one stack and one ceiling of 64.
GLINTFX_TEST(renderer_2d_facade_clip_shape_beyond_the_ceiling_counts_too_deep_once) {
    gltfx_rslt<gltfx_renderer_2d> made = open_small_renderer();
    GLINTFX_CHECK(!made.has_error());
    gltfx_renderer_2d &renderer = made.value();
    renderer.begin_frame(gltfx_frame_2d_desc{});
    for (int i = 0; i < 64; ++i) {
        renderer.push_clip_rect(
            gltfx_rect_screen{gltfx_vec2_screen{0.0F, 0.0F}, gltfx_vec2_screen{50.0F, 50.0F}});
    }
    renderer.push_clip_shape(rounded_shape(8.0F, gltfx_clip_edge::hard));
    for (int i = 0; i < 65; ++i) {
        renderer.pop_clip();
    }
    GLINTFX_CHECK(!renderer.finish_frame().has_error());
    const gltfx_frame_2d_report report = renderer.last_frame_report();
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{1});
    GLINTFX_CHECK_EQ(static_cast<int>(report.first_clip_refusal),
                     static_cast<int>(gltfx_clip_refusal::too_deep));
}

// Leader, 28/12/2026: the radius ceiling is fixed and large, the same on any screen. A radius of
// 5000 pixels on a 100 x 60 surface is drawn.
GLINTFX_TEST(renderer_2d_facade_clip_shape_radius_beyond_the_screen_is_accepted) {
    gltfx_rslt<gltfx_renderer_2d> made = open_small_renderer();
    GLINTFX_CHECK(!made.has_error());
    gltfx_clip_shape shape = rounded_shape(5000.0F, gltfx_clip_edge::smooth);
    shape.rect.size = gltfx_vec2_screen{10000.0F, 10000.0F};
    shape.rect.corner = gltfx_vec2_screen{-1450.0F, -1450.0F};
    const gltfx_frame_2d_report report = frame_under_shape(made.value(), shape);
    GLINTFX_CHECK_EQ(report.clip_calls_refused, std::uint64_t{0});
    GLINTFX_CHECK_EQ(card.range_binds, 1);
}
