// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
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
constexpr GLint k_viewport_location = 11;
constexpr GLint k_encode_location = 12;
constexpr GLint k_textured_location = 13;        // T4b-B1: u_textured
constexpr GLint k_texture_location = 14;         // T4b-B1: u_texture
constexpr GLint k_stencil_discard_location = 15; // R2D-SPRITE-SHADE H3b: u_stencil_discard
constexpr GLenum k_stencil_test = 0x0B90;
constexpr GLbitfield k_stencil_buffer_bit = 0x00000400;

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
    std::vector<unsigned char> index_bytes;  // the last sub-data sent to the element-array buffer
    std::vector<int> draw_counts;
    std::pair<float, float> viewport_uniform{-1.0F, -1.0F};
    int encode_uniform = -1;
    int gl_calls = 0;
    GLuint current_program = 0;
    GLuint current_vao = 0;
    GLuint program_at_draw = 0;
    std::array<int, 65536> cap_state{}; // 0 unknown, 1 enabled, 2 disabled, by enumerator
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
    card.texture_at_draw.push_back(card.bound_texture);
    card.textured_at_draw.push_back(card.textured_uniform);
    card.stencil_discard_at_draw.push_back(card.stencil_discard_uniform);
    card.stencil_test_at_draw.push_back(card.cap_state.at(k_stencil_test) == 1);
    card.color_at_draw.push_back(card.color_on);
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
}
void GLINTFX_GL_APIENTRY f_uniform2f(GLint location, GLfloat x, GLfloat y) {
    GLINTFX_COUNT();
    if (location == k_viewport_location) {
        card.viewport_uniform = {x, y};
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
void GLINTFX_GL_APIENTRY f_enable(GLenum cap) {
    GLINTFX_COUNT();
    card.cap_state.at(cap) = 1;
}
void GLINTFX_GL_APIENTRY f_disable(GLenum cap) {
    GLINTFX_COUNT();
    card.cap_state.at(cap) = 2;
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

// The public rule of the report: every submitted piece ends in exactly one of four places.

constexpr gltfx_rgba k_red{1.0F, 0.0F, 0.0F, 1.0F};
constexpr glintfx::gltfx_draw_layer k_layer_0{0};

// The floats of one vertex sent to the card: {x, y, u, v, r, g, b, a, q} (T4a, D-W8-406).

// The first vertex of the k-th piece drawn: {x, y, u, v, r, g, b, a, q} as floats, 4 vertices a
// piece.

// Counts every growth the renderer asks for (S2b-fix1, M9): a call that must store nothing is
// proved by this count staying where it was.

// The k-th vertex sent, field f of {x, y, u, v, r, g, b, a, q}: a triangle piece has no fixed four.

// The k-th index sent to the element-array buffer, or 0xFFFFFFFF when fewer were sent.

// The indices sent to the element-array buffer, in order.

} // namespace

GLINTFX_TEST(renderer_2d_impl_fill_polygon_too_many_crossings_is_refused_once) {
    reset();
    renderer_2d_impl *renderer = make(true);
    // Rule 6: a star {N/M} with near-diameter chords crosses itself beyond the library's ceiling.
    std::vector<glintfx::gltfx_vec2_world> star;
    constexpr std::int64_t kN = 640;
    constexpr std::int64_t kM = 319;
    for (std::int64_t i = 0; i < kN; ++i) {
        const double angle = 2.0 * 3.14159265358979323846 * static_cast<double>((kM * i) % kN) /
                             static_cast<double>(kN);
        star.push_back(glintfx::gltfx_vec2_world{std::round(4096.0 * std::cos(angle)),
                                                 std::round(4096.0 * std::sin(angle))});
    }
    renderer->begin_frame(gltfx_frame_2d_desc{});
    renderer->fill_polygon(glintfx::gltfx_polygon_world{star, std::vector<std::uint32_t>{kN}},
                           glintfx::gltfx_fill_rule::nonzero, k_red, k_layer_0);
    const auto report = renderer->finish_frame();
    GLINTFX_CHECK(report.has_value());
    GLINTFX_CHECK_EQ(report.value().pieces_refused_too_many_crossings, std::uint64_t{1});
    GLINTFX_CHECK_EQ(report.value().pieces_drawn, std::uint64_t{0});
    renderer_2d_impl::destroy(renderer);
}

// The points are read only during the call: the card gets the same pixels whether the caller's list
// lives on after the call or is destroyed right after it (R11, the borrowed lists).
