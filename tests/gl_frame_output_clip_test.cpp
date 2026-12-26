// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <glintfx/core/color.hpp>

#include "draw2d/gl_frame_output.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gl_frame_output_clip_test.cpp - R2D-CLIP-SHAPE F3: the clip shapes in the draw loop, read as the
// ORDER of the GL calls a table of fakes receives. No window, no driver (GL-09): the pixels are
// proved later (F5). The frame output is driven directly because no public path pushes a shape yet.

using namespace glintfx::draw2d;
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

constexpr GLenum k_uniform_buffer = 0x8A11;
constexpr std::uint32_t k_side = 800;

struct fake_card {
    GLuint next_id = 1;
    std::vector<GLuint> programs; // common, frame, clip, clip frame: the order build() makes them
    std::vector<std::string> log;
    GLenum error_after_uniform_data = 0;
    GLenum error_after_draw = 0;
    GLenum pending_error = 0;
};
fake_card card;

void note(const std::string &line) { card.log.push_back(line); }
std::string num(long long value) { return std::to_string(value); }

GLuint GLINTFX_GL_APIENTRY f_create(GLenum) { return card.next_id++; }
GLuint GLINTFX_GL_APIENTRY f_create_program() {
    card.programs.push_back(card.next_id);
    return card.next_id++;
}
void GLINTFX_GL_APIENTRY f_shader_source(GLuint, GLsizei, const GLchar *const *, const GLint *) {}
void GLINTFX_GL_APIENTRY f_one(GLuint) {}
void GLINTFX_GL_APIENTRY f_attach(GLuint, GLuint) {}
void GLINTFX_GL_APIENTRY f_get_iv(GLuint, GLenum, GLint *out) { *out = 1; }
void GLINTFX_GL_APIENTRY f_get_log(GLuint, GLsizei, GLsizei *length, GLchar *) { *length = 0; }
GLint GLINTFX_GL_APIENTRY f_location(GLuint, const GLchar *) { return 1; }
void GLINTFX_GL_APIENTRY f_gen(GLsizei n, GLuint *ids) {
    for (GLsizei i = 0; i < n; ++i) {
        ids[i] = card.next_id++;
    }
}
void GLINTFX_GL_APIENTRY f_delete_many(GLsizei, const GLuint *) {}
GLuint GLINTFX_GL_APIENTRY f_block_index(GLuint, const GLchar *) { return 0; }
void GLINTFX_GL_APIENTRY f_block_binding(GLuint, GLuint, GLuint) {}
void GLINTFX_GL_APIENTRY f_bind_array(GLuint) { note("vao"); }
void GLINTFX_GL_APIENTRY f_use_program(GLuint id) {
    for (std::size_t i = 0; i < card.programs.size(); ++i) {
        if (card.programs[i] == id) {
            static constexpr std::array<const char *, 4> names{"common", "frame", "clip",
                                                               "clip_frame"};
            note(std::string("use ") + names.at(i));
            return;
        }
    }
    note("use none");
}
void GLINTFX_GL_APIENTRY f_bind_buffer(GLenum target, GLuint id) {
    if (target == k_uniform_buffer) {
        note(id == 0 ? "ubo_bind none" : "ubo_bind");
    } else {
        note("bind_buffer");
    }
}
void GLINTFX_GL_APIENTRY f_bind_range(GLenum, GLuint point, GLuint, GLintptr offset,
                                      GLsizeiptr size) {
    note("range " + num(point) + " " + num(offset) + " " + num(size));
}
void GLINTFX_GL_APIENTRY f_bind_base(GLenum, GLuint point, GLuint id) {
    note("base " + num(point) + " " + num(id));
}
void GLINTFX_GL_APIENTRY f_buffer_data(GLenum target, GLsizeiptr, const void *, GLenum) {
    note(target == k_uniform_buffer ? "ubo_data" : "data");
    if (target == k_uniform_buffer && card.error_after_uniform_data != 0) {
        card.pending_error = card.error_after_uniform_data;
        card.error_after_uniform_data = 0;
    }
}
void GLINTFX_GL_APIENTRY f_sub_data(GLenum target, GLintptr, GLsizeiptr, const void *) {
    note(target == k_uniform_buffer ? "ubo_sub_data" : "sub_data");
}
void GLINTFX_GL_APIENTRY f_enable_attrib(GLuint) {}
void GLINTFX_GL_APIENTRY f_attrib_pointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *) {
}
void GLINTFX_GL_APIENTRY f_draw(GLenum, GLsizei count, GLenum, const void *) {
    note("draw " + num(count));
    if (card.error_after_draw != 0) {
        card.pending_error = card.error_after_draw;
        card.error_after_draw = 0;
    }
}
GLenum GLINTFX_GL_APIENTRY f_get_error() {
    const GLenum error = card.pending_error;
    card.pending_error = 0;
    return error;
}
void GLINTFX_GL_APIENTRY f_clear_color(GLfloat, GLfloat, GLfloat, GLfloat) {}
void GLINTFX_GL_APIENTRY f_clear(GLbitfield) { note("clear"); }
void GLINTFX_GL_APIENTRY f_uniform2f(GLint, GLfloat, GLfloat) { note("uniform2f"); }
void GLINTFX_GL_APIENTRY f_uniform1i(GLint, GLint) { note("uniform1i"); }
void GLINTFX_GL_APIENTRY f_bind_texture(GLenum, GLuint) { note("texture"); }
void GLINTFX_GL_APIENTRY f_enum(GLenum) {}
void GLINTFX_GL_APIENTRY f_enable(GLenum cap) { note("enable " + num(cap)); }
void GLINTFX_GL_APIENTRY f_disable(GLenum cap) { note("disable " + num(cap)); }
void GLINTFX_GL_APIENTRY f_scissor(GLint x, GLint y, GLsizei w, GLsizei h) {
    note("scissor " + num(x) + " " + num(y) + " " + num(w) + " " + num(h));
}
void GLINTFX_GL_APIENTRY f_enum_uint(GLenum, GLuint) {}
void GLINTFX_GL_APIENTRY f_get_integerv(GLenum pname, GLint *out) {
    *out = pname == 0x8A34 ? 256 : 0;
}
void GLINTFX_GL_APIENTRY f_enum_enum(GLenum, GLenum) {}
void GLINTFX_GL_APIENTRY f_blend4(GLenum, GLenum, GLenum, GLenum) {}
void GLINTFX_GL_APIENTRY f_color_mask(GLboolean, GLboolean, GLboolean, GLboolean) {}
void GLINTFX_GL_APIENTRY f_pixel_store(GLenum, GLint) {}
void GLINTFX_GL_APIENTRY f_stencil_func(GLenum, GLint, GLuint) {}
void GLINTFX_GL_APIENTRY f_stencil_op(GLenum, GLenum, GLenum) {}
void GLINTFX_GL_APIENTRY f_stencil_mask(GLuint) {}
void GLINTFX_GL_APIENTRY f_clear_stencil(GLint) {}

gl_function_table fake_table() {
    gl_function_table t;
    t.glCreateShader = &f_create;
    t.glCreateProgram = &f_create_program;
    t.glShaderSource = &f_shader_source;
    t.glCompileShader = &f_one;
    t.glGetShaderiv = &f_get_iv;
    t.glGetShaderInfoLog = &f_get_log;
    t.glDeleteShader = &f_one;
    t.glAttachShader = &f_attach;
    t.glDetachShader = &f_attach;
    t.glLinkProgram = &f_one;
    t.glGetProgramiv = &f_get_iv;
    t.glGetProgramInfoLog = &f_get_log;
    t.glDeleteProgram = &f_one;
    t.glGetUniformLocation = &f_location;
    t.glGenVertexArrays = &f_gen;
    t.glGenBuffers = &f_gen;
    t.glDeleteVertexArrays = &f_delete_many;
    t.glDeleteBuffers = &f_delete_many;
    t.glBindVertexArray = &f_bind_array;
    t.glBindBuffer = &f_bind_buffer;
    t.glBindBufferRange = &f_bind_range;
    t.glBindBufferBase = &f_bind_base;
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
    t.glViewport = [](GLint, GLint, GLsizei, GLsizei) {};
    t.glStencilFunc = &f_stencil_func;
    t.glStencilOp = &f_stencil_op;
    t.glStencilMask = &f_stencil_mask;
    t.glClearStencil = &f_clear_stencil;
    t.glGetIntegerv = &f_get_integerv;
    t.glGetUniformBlockIndex = &f_block_index;
    t.glUniformBlockBinding = &f_block_binding;
    return t;
}

bool refuse_growth = false;
batch_allocator refusable_allocator() {
    return batch_allocator{[](void *block, std::size_t bytes) noexcept -> void * {
                               return refuse_growth
                                          ? nullptr
                                          : default_batch_allocator().reallocate(block, bytes);
                           },
                           default_batch_allocator().release};
}

// One renderer output with its clip stack and pieces, on a fresh fake card.
struct scene {
    gl_function_table table;
    gl_frame_output output;
    clip_stack clips;
    piece_list pieces;
    frame_tally tally;
    std::size_t added = 0;

    scene()
        : table((card = fake_card{}, fake_table())), output(table, refusable_allocator(), true) {
        GLINTFX_CHECK(output.build(16).has_value());
        clips.reset_frame(k_side, k_side);
        pieces.attach_clips(&clips);
        refuse_growth = false;
        tally.begin_frame();
        card.log.clear();
    }
    ~scene() { output.release(); }

    void quad() {
        const quad_corners_pixel corners{
            {{10.0F, 10.0F}, {20.0F, 10.0F}, {20.0F, 20.0F}, {10.0F, 20.0F}}};
        GLINTFX_CHECK(pieces.add(corners, glintfx::gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}, 0));
    }
    void frame() {
        std::array<frame_quad, 1> quads{};
        quads[0].corners = {{{10.0F, 10.0F}, {20.0F, 10.0F}, {20.0F, 20.0F}, {10.0F, 20.0F}}};
        GLINTFX_CHECK(pieces.add_frame(frame_piece_input{quads, 7, false}, 0));
    }
    // A rounded shape; a negative width makes one the clip block refuses.
    void shape(double x, double width = 100.0) {
        clip_shape s;
        s.x = x;
        s.y = 10.0;
        s.w = width;
        s.h = 100.0;
        s.corners = {{8.0, 8.0}, {8.0, 8.0}, {8.0, 8.0}, {8.0, 8.0}};
        clips.push_shape(s, clip_shape_extent{x, 10.0, x + 100.0, 110.0}, clip_refusal::none);
    }
    glintfx::gltfx_rslt<segment_draw> draw() {
        const clip_segment segment{clips, k_side, k_side};
        added = output.add_pieces_in_paint_order(pieces, tally, segment);
        return output.upload_and_draw(segment);
    }
    glintfx::gltfx_frame_2d_report report() {
        (void)tally.finish();
        return tally.last_report();
    }
};

// The position of the first line starting with `prefix` at or after `from`, or -1.
int find(const std::string &prefix, int from = 0) {
    for (std::size_t i = static_cast<std::size_t>(from < 0 ? 0 : from); i < card.log.size(); ++i) {
        if (card.log[i].starts_with(prefix)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}
int count(const std::string &prefix) {
    int found = 0;
    for (const std::string &line : card.log) {
        found += line.starts_with(prefix) ? 1 : 0;
    }
    return found;
}
// The last program in use before the line at `position`.
std::string program_at(int position) {
    for (int i = position; i >= 0; --i) {
        if (card.log[static_cast<std::size_t>(i)].starts_with("use ")) {
            return card.log[static_cast<std::size_t>(i)];
        }
    }
    return {};
}
int clip_calls() { return count("ubo_") + count("range ") + count("base ") + count("use clip"); }

// A frame with no shape: the calls are the ones of before the shapes existed, one by one.
void a_frame_without_shapes_makes_no_new_call() {
    scene s;
    s.quad();
    GLINTFX_CHECK(s.draw().has_value());
    const std::vector<std::string> expected{
        "vao",           "bind_buffer",  "data",         "sub_data",      "bind_buffer",
        "data",          "sub_data",     "enable 3042",  "disable 35977", "disable 3058",
        "disable 32926", "disable 2929", "disable 2960", "disable 3089",  "disable 2884",
        "enable 36281",  "use common",   "vao",          "bind_buffer",   "bind_buffer",
        "uniform2f",     "uniform1i",    "uniform1i",    "uniform1i",     "uniform1i",
        "draw 6"};
    GLINTFX_CHECK_EQ(clip_calls(), 0);
    GLINTFX_CHECK(card.log == expected);
}

// A shaped quad: one upload, the chain bound at point 0 and the clip program in use at the draw,
// and point 0 released after it.
void a_shaped_quad_uploads_binds_draws_and_releases() {
    scene s;
    s.shape(10.0);
    s.quad();
    GLINTFX_CHECK(s.draw().has_value());
    const int upload = find("ubo_data");
    const int range = find("range 0 0 4112");
    const int draw = find("draw ");
    const int release = find("base 0 0");
    GLINTFX_CHECK_EQ(count("ubo_data"), 1);
    GLINTFX_CHECK(upload >= 0 && range > upload && draw > range && release > draw);
    GLINTFX_CHECK(program_at(draw) == "use clip");
    GLINTFX_CHECK(program_at(release) == "use common");
    GLINTFX_CHECK(find("uniform2f", find("use clip")) >= 0);
}

// The same chain again binds nothing; another chain binds at the next aligned offset; one upload.
void one_upload_per_segment_and_one_bind_per_chain_change() {
    scene s;
    s.shape(10.0);
    s.quad();
    s.quad();
    s.clips.pop();
    s.shape(200.0);
    s.quad();
    GLINTFX_CHECK(s.draw().has_value());
    GLINTFX_CHECK_EQ(count("ubo_data"), 1);
    GLINTFX_CHECK_EQ(count("range "), 2);
    GLINTFX_CHECK_EQ(count("range 0 0 4112"), 1);
    GLINTFX_CHECK_EQ(count("range 0 256 4112"), 1);
}

// Plain, shaped, plain: the variant goes in and out with the run.
void the_variant_is_chosen_run_by_run() {
    scene s;
    s.quad();
    s.shape(10.0);
    s.quad();
    s.clips.pop();
    s.quad();
    GLINTFX_CHECK(s.draw().has_value());
    const int first = find("draw ");
    const int second = find("draw ", first + 1);
    const int third = find("draw ", second + 1);
    GLINTFX_CHECK(program_at(first) == "use common");
    GLINTFX_CHECK(program_at(second) == "use clip");
    GLINTFX_CHECK(third > second && program_at(third) == "use common");
}

// The tiles of a frame under a shape use the clip variant of the frame program.
void a_shaped_frame_uses_the_clip_frame_program() {
    scene s;
    s.shape(10.0);
    s.frame();
    GLINTFX_CHECK(s.draw().has_value());
    GLINTFX_CHECK(program_at(find("draw ")) == "use clip_frame");
    GLINTFX_CHECK(find("uniform2f", find("use clip_frame")) >= 0);
    GLINTFX_CHECK_EQ(count("range "), 1);
}

// A chain the block refuses: the run is still drawn, under the empty clip, with no uniform call.
void a_refused_chain_draws_under_the_empty_clip() {
    scene s;
    s.shape(10.0, -1.0);
    s.quad();
    GLINTFX_CHECK(s.draw().has_value());
    const int draw = find("draw ");
    const int box = find("scissor 0 ");
    GLINTFX_CHECK(box >= 0 && box < draw);
    GLINTFX_CHECK(card.log[static_cast<std::size_t>(box)].ends_with(" 0 0"));
    GLINTFX_CHECK(program_at(draw) == "use common");
    GLINTFX_CHECK_EQ(clip_calls(), 0);
}

// No memory for the chain: the pieces under that clip are not drawn and the report counts them.
void a_chain_without_memory_counts_the_piece_as_out_of_memory() {
    scene s;
    s.quad();
    s.shape(10.0);
    s.quad();
    s.quad();
    refuse_growth = true;
    GLINTFX_CHECK(s.draw().has_value());
    refuse_growth = false;
    GLINTFX_CHECK_EQ(s.added, std::size_t{1});
    GLINTFX_CHECK_EQ(count("draw "), 1);
    GLINTFX_CHECK_EQ(count("draw 6"), 1);
    GLINTFX_CHECK_EQ(clip_calls(), 0);
    GLINTFX_CHECK_EQ(s.report().pieces_dropped_out_of_memory, std::uint64_t{2});
}

// The payload upload fails: the error comes back, the frame is still drawn with the shaped run
// empty, and the uniform point is released.
void a_failed_upload_draws_the_shape_empty_and_releases() {
    scene s;
    s.shape(10.0);
    s.quad();
    card.error_after_uniform_data = 0x0505;
    const auto result = s.draw();
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value().clip_sent.has_error());
    GLINTFX_CHECK_EQ(result.value().counts.calls, std::uint64_t{1});
    const int draw = find("draw ");
    GLINTFX_CHECK(draw >= 0 && program_at(draw) == "use common");
    GLINTFX_CHECK_EQ(count("range "), 0);
    GLINTFX_CHECK(find("base 0 0") > draw);
}

// A refused draw still releases the uniform point.
void a_failed_draw_releases_the_uniform_point() {
    scene s;
    s.shape(10.0);
    s.quad();
    card.error_after_draw = 0x0502;
    GLINTFX_CHECK(!s.draw().has_value());
    GLINTFX_CHECK_EQ(count("base 0 0"), 1);
}

} // namespace

GLINTFX_TEST(gl_frame_output_clip_no_shape_no_new_call) {
    a_frame_without_shapes_makes_no_new_call();
}
GLINTFX_TEST(gl_frame_output_clip_shaped_quad) { a_shaped_quad_uploads_binds_draws_and_releases(); }
GLINTFX_TEST(gl_frame_output_clip_one_upload_one_bind_per_change) {
    one_upload_per_segment_and_one_bind_per_chain_change();
}
GLINTFX_TEST(gl_frame_output_clip_variant_per_run) { the_variant_is_chosen_run_by_run(); }
GLINTFX_TEST(gl_frame_output_clip_frame_variant) { a_shaped_frame_uses_the_clip_frame_program(); }
GLINTFX_TEST(gl_frame_output_clip_refused_chain) { a_refused_chain_draws_under_the_empty_clip(); }
GLINTFX_TEST(gl_frame_output_clip_no_memory_for_the_chain) {
    a_chain_without_memory_counts_the_piece_as_out_of_memory();
}
GLINTFX_TEST(gl_frame_output_clip_upload_error) {
    a_failed_upload_draws_the_shape_empty_and_releases();
}
GLINTFX_TEST(gl_frame_output_clip_draw_error) { a_failed_draw_releases_the_uniform_point(); }
