// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <print>
#include <string>
#include <vector>

#include <glintfx/core/color.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/sink.hpp>

#include "draw2d/clip_stack.hpp"
#include "draw2d/quad_vertices.hpp"
#include "draw2d/triangle_batch.hpp"
#include "draw2d/vertex_stream.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// vertex_stream_test.cpp - R2D-BATCH, fatia B3c (docs/plano-w7d.md sec. 4.3, R-B6). Proves the
// creation, the two ways of sending a batch and the draw of vertex_stream.hpp against a
// gl_function_table of FAKES that keep real storage for the buffers: what the fake buffer holds
// after the upload is compared BYTE FOR BYTE with the batch, so a wrong offset, size or order
// shows.
//
// A DECLARED DOWNGRADE (GODS_LAWS.md GL-09): no real driver is asked, so this proves the sequencing
// and the bytes, never the cost of either technique nor what a real driver does with a corrupted
// map; those are the live cells (tests/parity/draw2d_parity_test.cpp, printed as MEASURED). The
// literal GL enumerators are the vendored registry's, never the constants the code uses (D-P1-5's
// rule).

using glintfx::gltfx_err_code;
using glintfx::gltfx_log_event;
using glintfx::gltfx_log_set_sink;
using glintfx::gltfx_log_severity;
using glintfx::gltfx_log_sink;
using glintfx::gltfx_rgba;
using glintfx::gltfx_vec2_screen;
using glintfx::draw2d::batch_state;
using glintfx::draw2d::batch_vertex;
using glintfx::draw2d::create_vertex_stream;
using glintfx::draw2d::destroy_vertex_stream;
using glintfx::draw2d::draw_batch;
using glintfx::draw2d::quad_corners_pixel;
using glintfx::draw2d::triangle_batch;
using glintfx::draw2d::upload_batch;
using glintfx::draw2d::vertex_stream;
using glintfx::draw2d::vertex_upload_technique;
using glintfx::render::gl_function_table;
using glintfx::render::GLbitfield;
using glintfx::render::GLboolean;
using glintfx::render::GLenum;
using glintfx::render::GLint;
using glintfx::render::GLintptr;
using glintfx::render::GLsizei;
using glintfx::render::GLsizeiptr;
using glintfx::render::GLuint;

namespace {

constexpr GLenum k_array_buffer = 0x8892;
constexpr GLenum k_float = 0x1406;
constexpr GLenum k_unsigned_int = 0x1405;
constexpr GLenum k_triangles = 0x0004;
constexpr GLbitfield k_map_write_bit = 0x0002;
constexpr GLbitfield k_map_invalidate_buffer_bit = 0x0008;
constexpr GLenum k_texture_2d = 0x0DE1;
constexpr GLint k_textured_location = 11;        // where the fake program keeps u_textured (T4b-B1)
constexpr GLint k_stencil_discard_location = 12; // and u_stencil_discard (R2D-SPRITE-SHADE H3b)
constexpr glintfx::draw2d::batch_uniforms k_uniforms{k_textured_location,
                                                     k_stencil_discard_location};
constexpr GLenum k_stencil_test = 0x0B90;
constexpr GLenum k_scissor_test = 0x0C11; // GL_SCISSOR_TEST, as the vendored registry names it
constexpr GLenum k_always = 0x0207;
constexpr GLenum k_equal = 0x0202;
constexpr GLenum k_keep = 0x1E00;
constexpr GLenum k_incr = 0x1E02;
constexpr GLenum k_zero = 0;
constexpr GLbitfield k_stencil_buffer_bit = 0x00000400;

struct attrib_call {
    GLuint index = 0;
    GLint size = 0;
    GLenum type = 0;
    GLboolean normalized = 0;
    GLsizei stride = 0;
    std::uintptr_t offset = 0;
};
struct draw_call {
    GLenum mode = 0;
    GLsizei count = 0;
    GLenum type = 0;
    std::uintptr_t offset = 0;
};

// R2D-SPRITE-SHADE H3b: what one draw call saw of the stencil, the color mask and
// u_stencil_discard, and how many stencil clears came before it.
struct pass_seen {
    bool test = false;
    bool color = true;
    GLenum function = k_always;
    GLenum on_pass = k_keep;
    GLint discard = 0;
    int clears = 0;
};

// R2D-CLIP-RECT C3a: one event of the scissor model (see fake_gl::scissor_events).
struct scissor_event {
    char kind = 0;
    bool on = false;
    GLint x = 0;
    GLint y = 0;
    GLsizei w = 0;
    GLsizei h = 0;
};

struct texture_event {
    char kind = 0;
    std::int64_t first = 0;  // the target ('B') or the location ('U')
    std::int64_t second = 0; // the texture ('B') or the value ('U')
};

struct fake_gl {
    GLuint next_id = 1;
    bool gen_fails = false;        // glGen* leaves the ids at zero
    bool gen_buffers_fail = false; // only glGenBuffers does (the array WAS created)
    std::vector<GLenum>
        error_queue; // the GL error queue: glGetError pops the FRONT (what the consumer left,
                     // planted before the call, and what the fake raises below)
    GLenum endless_error = 0; // a GL that never empties its queue (glGetError always answers it)
    GLenum error_from_layout = 0;            // raised by the first glVertexAttribPointer
    GLenum error_from_first_buffer_data = 0; // raised by the FIRST glBufferData (the vertex buffer)
    GLenum error_from_second_buffer_data =
        0; // raised by the SECOND glBufferData (the index buffer)
    bool also_out_of_memory_from_first_buffer_data =
        false; // a SECOND error, out-of-memory, behind the first
    int buffer_data_calls = 0;
    GLenum error_from_draw = 0; // raised by glDrawElements
    int ignored_buffer_data_call =
        0; // CTO: this glBufferData raises OUT_OF_MEMORY and keeps the OLD store
    int get_error_calls = 0;
    bool map_returns_null = false;
    bool unmap_reports_corruption = false;
    std::array<std::vector<unsigned char>, 32> storage{};
    std::array<int, 32> orphan_calls{}; // glBufferData with a null pointer, per buffer id
    std::array<GLsizeiptr, 32> last_buffer_data_size{};
    std::array<int, 32> map_calls{};
    std::array<int, 32> unmap_calls{};
    std::array<GLbitfield, 32> last_map_access{};
    GLuint bound_array_buffer = 0;
    GLuint bound_element_buffer = 0;
    GLuint bound_vertex_array = 0;
    std::vector<attrib_call> attribs;
    std::vector<GLuint> enabled_attribs;
    std::vector<draw_call> draws;
    int vertex_arrays_created = 0;
    int vertex_arrays_deleted = 0;
    int buffers_created = 0;
    int buffers_deleted = 0;
    int gl_calls = 0; // every call of the table, to prove an empty batch calls none
    // T4b-B1: the texture binds, the u_textured settings and the draws, in the order made: 'B' is
    // glBindTexture(target, name), 'U' glUniform1i(location, value), 'D' glDrawElements.
    std::vector<texture_event> sequence;
    // R2D-SPRITE-SHADE H3b: the stencil and the color mask as GL keeps them (the state
    // set_gl_state_for_drawing() leaves: test off, color on, the GL defaults), u_stencil_discard as
    // the caller leaves it every flush (0), every call that touches them, and what each draw saw.
    bool stencil_test = false;
    bool color = true;
    GLenum stencil_function = k_always;
    GLenum stencil_on_pass = k_keep;
    GLint stencil_discard = 0;
    int stencil_clears = 0;
    int stencil_calls = 0;
    std::vector<pass_seen> seen;
    // N5a: the program bound by glUseProgram, every program bound in order, the program and the
    // array each draw saw, and the bytes each buffer was sent by glBufferSubData.
    GLuint bound_program = 0;
    std::vector<GLuint> program_binds;
    std::vector<GLuint> programs_at_draw;
    std::vector<GLuint> arrays_at_draw;
    std::array<GLsizeiptr, 32> sub_bytes{};
    // R2D-CLIP-RECT C3a: the scissor test and box as GL keeps them, and every event that touches
    // them: 'S' glScissor (new box), 'E' and 'D' the test on and off, 'C' a stencil clear and 'W' a
    // draw, each with the test as it was at that call (and the box, for 'W').
    bool scissor_on = false;
    GLint box_x = 0;
    GLint box_y = 0;
    GLsizei box_w = 0;
    GLsizei box_h = 0;
    std::vector<scissor_event> scissor_events;
};

fake_gl gl_state;

void reset() { gl_state = fake_gl{}; }

GLuint &bound(GLenum target) {
    return target == k_array_buffer ? gl_state.bound_array_buffer : gl_state.bound_element_buffer;
}

void GLINTFX_GL_APIENTRY fake_gen_vertex_arrays(GLsizei n, GLuint *arrays) {
    ++gl_state.gl_calls;
    for (GLsizei i = 0; i < n; ++i) {
        arrays[i] = gl_state.gen_fails ? 0 : gl_state.next_id++;
        gl_state.vertex_arrays_created += arrays[i] != 0 ? 1 : 0;
    }
}
void GLINTFX_GL_APIENTRY fake_gen_buffers(GLsizei n, GLuint *buffers) {
    ++gl_state.gl_calls;
    for (GLsizei i = 0; i < n; ++i) {
        buffers[i] = (gl_state.gen_fails || gl_state.gen_buffers_fail) ? 0 : gl_state.next_id++;
        gl_state.buffers_created += buffers[i] != 0 ? 1 : 0;
    }
}
void GLINTFX_GL_APIENTRY fake_delete_vertex_arrays(GLsizei n, const GLuint *arrays) {
    ++gl_state.gl_calls;
    for (GLsizei i = 0; i < n; ++i) {
        gl_state.vertex_arrays_deleted += arrays[i] != 0 ? 1 : 0;
    }
}
void GLINTFX_GL_APIENTRY fake_delete_buffers(GLsizei n, const GLuint *buffers) {
    ++gl_state.gl_calls;
    for (GLsizei i = 0; i < n; ++i) {
        gl_state.buffers_deleted += buffers[i] != 0 ? 1 : 0;
    }
}
void GLINTFX_GL_APIENTRY fake_bind_vertex_array(GLuint array) {
    ++gl_state.gl_calls;
    gl_state.bound_vertex_array = array;
}
void GLINTFX_GL_APIENTRY fake_bind_buffer(GLenum target, GLuint buffer) {
    ++gl_state.gl_calls;
    bound(target) = buffer;
}
void GLINTFX_GL_APIENTRY fake_buffer_data(GLenum target, GLsizeiptr size, const void *data,
                                          GLenum) {
    ++gl_state.gl_calls;
    ++gl_state.buffer_data_calls;
    if (gl_state.buffer_data_calls == 1 && gl_state.error_from_first_buffer_data != 0) {
        gl_state.error_queue.push_back(gl_state.error_from_first_buffer_data);
        if (gl_state.also_out_of_memory_from_first_buffer_data) {
            gl_state.error_queue.push_back(0x0505);
        }
    }
    if (gl_state.buffer_data_calls == 2 && gl_state.error_from_second_buffer_data != 0) {
        gl_state.error_queue.push_back(gl_state.error_from_second_buffer_data);
    }
    if (gl_state.ignored_buffer_data_call != 0 &&
        gl_state.buffer_data_calls == gl_state.ignored_buffer_data_call) {
        gl_state.error_queue.push_back(0x0505);
        return;
    }
    const GLuint id = bound(target);
    gl_state.storage[id].assign(static_cast<std::size_t>(size), 0);
    gl_state.last_buffer_data_size[id] = size;
    if (data == nullptr) {
        ++gl_state.orphan_calls[id];
    } else {
        std::memcpy(gl_state.storage[id].data(), data, static_cast<std::size_t>(size));
    }
}
void GLINTFX_GL_APIENTRY fake_buffer_sub_data(GLenum target, GLintptr offset, GLsizeiptr size,
                                              const void *data) {
    ++gl_state.gl_calls;
    gl_state.sub_bytes[bound(target)] += size;
    auto &store = gl_state.storage[bound(target)];
    if (static_cast<std::size_t>(offset + size) <= store.size()) {
        std::memcpy(store.data() + offset, data, static_cast<std::size_t>(size));
    }
}
void *GLINTFX_GL_APIENTRY fake_map_buffer_range(GLenum target, GLintptr offset, GLsizeiptr length,
                                                GLbitfield access) {
    ++gl_state.gl_calls;
    const GLuint id = bound(target);
    ++gl_state.map_calls[id];
    gl_state.last_map_access[id] = access;
    if (gl_state.map_returns_null ||
        static_cast<std::size_t>(offset + length) > gl_state.storage[id].size()) {
        return nullptr;
    }
    return gl_state.storage[id].data() + offset;
}
GLboolean GLINTFX_GL_APIENTRY fake_unmap_buffer(GLenum target) {
    ++gl_state.gl_calls;
    ++gl_state.unmap_calls[bound(target)];
    return gl_state.unmap_reports_corruption ? 0 : 1;
}
void GLINTFX_GL_APIENTRY fake_enable_vertex_attrib_array(GLuint index) {
    ++gl_state.gl_calls;
    gl_state.enabled_attribs.push_back(index);
}
void GLINTFX_GL_APIENTRY fake_vertex_attrib_pointer(GLuint index, GLint size, GLenum type,
                                                    GLboolean normalized, GLsizei stride,
                                                    const void *pointer) {
    ++gl_state.gl_calls;
    if (gl_state.attribs.empty() && gl_state.error_from_layout != 0) {
        gl_state.error_queue.push_back(gl_state.error_from_layout);
    }
    gl_state.attribs.push_back(
        {index, size, type, normalized, stride, reinterpret_cast<std::uintptr_t>(pointer)});
}
void GLINTFX_GL_APIENTRY fake_draw_elements(GLenum mode, GLsizei count, GLenum type,
                                            const void *indices) {
    ++gl_state.gl_calls;
    if (gl_state.error_from_draw != 0) {
        gl_state.error_queue.push_back(gl_state.error_from_draw);
    }
    gl_state.draws.push_back({mode, count, type, reinterpret_cast<std::uintptr_t>(indices)});
    gl_state.programs_at_draw.push_back(gl_state.bound_program);
    gl_state.arrays_at_draw.push_back(gl_state.bound_vertex_array);
    gl_state.sequence.push_back({'D', 0, 0});
    gl_state.seen.push_back({gl_state.stencil_test, gl_state.color, gl_state.stencil_function,
                             gl_state.stencil_on_pass, gl_state.stencil_discard,
                             gl_state.stencil_clears});
    gl_state.scissor_events.push_back(
        {'W', gl_state.scissor_on, gl_state.box_x, gl_state.box_y, gl_state.box_w, gl_state.box_h});
}
void GLINTFX_GL_APIENTRY fake_bind_texture(GLenum target, GLuint texture) {
    ++gl_state.gl_calls;
    gl_state.sequence.push_back({'B', target, texture});
}
void GLINTFX_GL_APIENTRY fake_uniform1i(GLint location, GLint value) {
    ++gl_state.gl_calls;
    // R2D-SPRITE-SHADE H3b: u_stencil_discard is a stencil call, kept apart from the texture
    // sequence (T4b-B1), which counts the binds, the u_textured settings and the draws only.
    if (location == k_stencil_discard_location) {
        ++gl_state.stencil_calls;
        gl_state.stencil_discard = value;
        return;
    }
    gl_state.sequence.push_back({'U', location, value});
}
// R2D-SPRITE-SHADE H3b: the calls of gl_stencil_contract.hpp, each one counted.
void stencil_cap(GLenum cap, bool on) {
    ++gl_state.gl_calls;
    if (cap == k_stencil_test) {
        ++gl_state.stencil_calls;
        gl_state.stencil_test = on;
    }
}
void GLINTFX_GL_APIENTRY fake_enable(GLenum cap) {
    stencil_cap(cap, true);
    if (cap == k_scissor_test) {
        gl_state.scissor_on = true;
        gl_state.scissor_events.push_back({'E', true, 0, 0, 0, 0});
    }
}
void GLINTFX_GL_APIENTRY fake_disable(GLenum cap) {
    stencil_cap(cap, false);
    if (cap == k_scissor_test) {
        gl_state.scissor_on = false;
        gl_state.scissor_events.push_back({'D', false, 0, 0, 0, 0});
    }
}
void GLINTFX_GL_APIENTRY fake_scissor(GLint x, GLint y, GLsizei w, GLsizei h) {
    ++gl_state.gl_calls;
    gl_state.box_x = x;
    gl_state.box_y = y;
    gl_state.box_w = w;
    gl_state.box_h = h;
    gl_state.scissor_events.push_back({'S', gl_state.scissor_on, x, y, w, h});
}
void GLINTFX_GL_APIENTRY fake_color_mask(GLboolean r, GLboolean, GLboolean, GLboolean) {
    ++gl_state.gl_calls;
    ++gl_state.stencil_calls;
    gl_state.color = r != 0;
}
void GLINTFX_GL_APIENTRY fake_stencil_func(GLenum function, GLint, GLuint) {
    ++gl_state.gl_calls;
    ++gl_state.stencil_calls;
    gl_state.stencil_function = function;
}
void GLINTFX_GL_APIENTRY fake_stencil_op(GLenum, GLenum, GLenum on_pass) {
    ++gl_state.gl_calls;
    ++gl_state.stencil_calls;
    gl_state.stencil_on_pass = on_pass;
}
void GLINTFX_GL_APIENTRY fake_stencil_mask(GLuint) {
    ++gl_state.gl_calls;
    ++gl_state.stencil_calls;
}
void GLINTFX_GL_APIENTRY fake_clear_stencil(GLint) {
    ++gl_state.gl_calls;
    ++gl_state.stencil_calls;
}
void GLINTFX_GL_APIENTRY fake_clear(GLbitfield mask) {
    ++gl_state.gl_calls;
    ++gl_state.stencil_calls;
    if ((mask & k_stencil_buffer_bit) != 0) {
        ++gl_state.stencil_clears;
        gl_state.scissor_events.push_back({'C', gl_state.scissor_on, 0, 0, 0, 0});
    }
}
GLenum GLINTFX_GL_APIENTRY fake_get_error() {
    ++gl_state.gl_calls;
    ++gl_state.get_error_calls;
    if (gl_state.endless_error != 0) {
        return gl_state.endless_error;
    }
    if (gl_state.error_queue.empty()) {
        return 0;
    }
    const GLenum error = gl_state.error_queue.front();
    gl_state.error_queue.erase(gl_state.error_queue.begin());
    return error;
}

void GLINTFX_GL_APIENTRY fake_use_program(GLuint program) {
    ++gl_state.gl_calls;
    gl_state.bound_program = program;
    gl_state.program_binds.push_back(program);
}

gl_function_table fake_table() {
    gl_function_table table;
    table.glUseProgram = &fake_use_program;
    table.glGenVertexArrays = &fake_gen_vertex_arrays;
    table.glGenBuffers = &fake_gen_buffers;
    table.glDeleteVertexArrays = &fake_delete_vertex_arrays;
    table.glDeleteBuffers = &fake_delete_buffers;
    table.glBindVertexArray = &fake_bind_vertex_array;
    table.glBindBuffer = &fake_bind_buffer;
    table.glBufferData = &fake_buffer_data;
    table.glBufferSubData = &fake_buffer_sub_data;
    table.glMapBufferRange = &fake_map_buffer_range;
    table.glUnmapBuffer = &fake_unmap_buffer;
    table.glEnableVertexAttribArray = &fake_enable_vertex_attrib_array;
    table.glVertexAttribPointer = &fake_vertex_attrib_pointer;
    table.glDrawElements = &fake_draw_elements;
    table.glGetError = &fake_get_error;
    table.glBindTexture = &fake_bind_texture;
    table.glUniform1i = &fake_uniform1i;
    table.glEnable = &fake_enable;
    table.glDisable = &fake_disable;
    table.glColorMask = &fake_color_mask;
    table.glStencilFunc = &fake_stencil_func;
    table.glStencilOp = &fake_stencil_op;
    table.glStencilMask = &fake_stencil_mask;
    table.glClearStencil = &fake_clear_stencil;
    table.glClear = &fake_clear;
    table.glScissor = &fake_scissor;
    return table;
}

constexpr gltfx_rgba k_red{1.0F, 0.0F, 0.0F, 1.0F};
constexpr batch_state k_state_a{1, 2, 3};
constexpr batch_state k_state_b{1, 9, 3};

[[nodiscard]] quad_corners_pixel square_at(float x, float y, float size) {
    return quad_corners_pixel{gltfx_vec2_screen{x, y}, gltfx_vec2_screen{x + size, y},
                              gltfx_vec2_screen{x + size, y + size},
                              gltfx_vec2_screen{x, y + size}};
}

void fill(triangle_batch &batch, int pieces, bool alternate_states) {
    for (int i = 0; i < pieces; ++i) {
        const batch_state state = (alternate_states && (i % 2 == 1)) ? k_state_b : k_state_a;
        GLINTFX_CHECK(batch.add_quad(square_at(static_cast<float>(i), 1.0F, 2.0F), k_red, state));
    }
}

[[nodiscard]] bool bytes_equal(const std::vector<unsigned char> &stored, const void *expected,
                               std::size_t size) {
    return stored.size() >= size && std::memcmp(stored.data(), expected, size) == 0;
}

// The log sink of the test: every event, its text copied out (an event is valid only during the
// call).
struct captured_event {
    std::string name;
    std::string category;
    gltfx_log_severity severity = gltfx_log_severity::unknown;
    std::string field_name;
    std::uint64_t field_value = 0;
};
std::vector<captured_event> captured;

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void capture_sink(void *, const gltfx_log_event &event) noexcept {
    captured_event entry;
    entry.name = std::string(event.name());
    entry.category = std::string(event.category());
    entry.severity = event.severity();
    if (!event.fields().empty()) {
        entry.field_name = std::string(event.fields()[0].name);
        entry.field_value = event.fields()[0].value.unsigned_integer();
    }
    captured.push_back(entry);
}

void arm_log() {
    captured.clear();
    gltfx_log_set_sink(gltfx_log_sink{&capture_sink, nullptr, gltfx_log_severity::trace});
}
void disarm_log() { gltfx_log_set_sink(gltfx_log_sink{}); }

} // namespace

GLINTFX_TEST(vertex_stream_creation_describes_the_layout_and_leaves_everything_unbound) {
    reset();
    const gl_function_table table = fake_table();
    auto created = create_vertex_stream(table);
    GLINTFX_CHECK(created.has_value());
    const vertex_stream stream = created.value();
    GLINTFX_CHECK(stream.vertex_array != 0 && stream.vertex_buffer != 0 &&
                  stream.index_buffer != 0);
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_created, 1);
    GLINTFX_CHECK_EQ(gl_state.buffers_created, 2);
    GLINTFX_CHECK_EQ(gl_state.attribs.size(), std::size_t{4});
    // position float2 @0, texture coordinate float2 @8, color float4 @16, q float @32 (T4a,
    // D-W8-406), stride 36, not normalized
    GLINTFX_CHECK_EQ(gl_state.attribs[0].index, GLuint{0});
    GLINTFX_CHECK_EQ(gl_state.attribs[0].size, 2);
    GLINTFX_CHECK_EQ(gl_state.attribs[0].type, k_float);
    GLINTFX_CHECK_EQ(gl_state.attribs[0].stride, 36);
    GLINTFX_CHECK_EQ(gl_state.attribs[0].offset, std::uintptr_t{0});
    GLINTFX_CHECK_EQ(gl_state.attribs[1].index, GLuint{1});
    GLINTFX_CHECK_EQ(gl_state.attribs[1].size, 2);
    GLINTFX_CHECK_EQ(gl_state.attribs[1].stride, 36);
    GLINTFX_CHECK_EQ(gl_state.attribs[1].offset, std::uintptr_t{8});
    GLINTFX_CHECK_EQ(gl_state.attribs[2].index, GLuint{2});
    GLINTFX_CHECK_EQ(gl_state.attribs[2].size, 4);
    GLINTFX_CHECK_EQ(gl_state.attribs[2].stride, 36);
    GLINTFX_CHECK_EQ(gl_state.attribs[2].offset, std::uintptr_t{16});
    GLINTFX_CHECK_EQ(gl_state.attribs[3].index, GLuint{3});
    GLINTFX_CHECK_EQ(gl_state.attribs[3].size, 1);
    GLINTFX_CHECK_EQ(gl_state.attribs[3].stride, 36);
    GLINTFX_CHECK_EQ(gl_state.attribs[3].offset, std::uintptr_t{32});
    for (const auto &attrib : gl_state.attribs) {
        GLINTFX_CHECK_EQ(attrib.type, k_float);
        GLINTFX_CHECK_EQ(attrib.normalized, GLboolean{0});
    }
    GLINTFX_CHECK_EQ(gl_state.enabled_attribs.size(), std::size_t{4});
    GLINTFX_CHECK_EQ(gl_state.bound_vertex_array, GLuint{0});
    GLINTFX_CHECK_EQ(gl_state.bound_array_buffer, GLuint{0});
    // (the element-array binding is state OF the vertex array, which is unbound: not asserted here)
}

GLINTFX_TEST(vertex_stream_creation_failure_is_out_of_memory_and_leaves_no_object) {
    reset();
    gl_state.gen_fails = true;
    const gl_function_table table = fake_table();
    const auto failed = create_vertex_stream(table);
    GLINTFX_CHECK(failed.has_error());
    // glGen* answered 0 with NOTHING in the queue (a lost or not-current context): not
    // out_of_memory, since glGen* allocates no storage - platform_failure with the token of the
    // step and no GL code.
    GLINTFX_CHECK(failed.err().code() == gltfx_err_code::platform_failure);
    GLINTFX_CHECK(failed.err().rejected_value() == "vertex_array_create");
    GLINTFX_CHECK_EQ(failed.err().os_error_code(), std::int64_t{0});
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_created, gl_state.vertex_arrays_deleted);
    GLINTFX_CHECK_EQ(gl_state.buffers_created, gl_state.buffers_deleted);

    // The array was created but the buffers were not: the array must not be leaked.
    reset();
    gl_state.gen_buffers_fail = true;
    const gl_function_table table3 = fake_table();
    const auto half = create_vertex_stream(table3);
    GLINTFX_CHECK(half.has_error());
    GLINTFX_CHECK(half.err().code() == gltfx_err_code::platform_failure);
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_created, 1);
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_deleted, 1);

    // A GL error while describing the layout is the same failure, with nothing left alive.
    reset();
    const gl_function_table table2 = fake_table();
    gl_state.error_from_layout = 0x0505; // GL_OUT_OF_MEMORY, raised while describing the layout
    const auto errored = create_vertex_stream(table2);
    GLINTFX_CHECK(errored.has_error());
    GLINTFX_CHECK(errored.err().code() == gltfx_err_code::out_of_memory);
    GLINTFX_CHECK(errored.err().rejected_value() == "vertex_array_create");
    GLINTFX_CHECK_EQ(errored.err().os_error_code(), std::int64_t{0x0505});
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_created, gl_state.vertex_arrays_deleted);
    GLINTFX_CHECK_EQ(gl_state.buffers_created, gl_state.buffers_deleted);
}

GLINTFX_TEST(vertex_stream_both_techniques_put_the_exact_bytes_in_both_buffers) {
    for (const vertex_upload_technique technique :
         {vertex_upload_technique::orphan_and_sub_data,
          vertex_upload_technique::map_range_invalidate}) {
        reset();
        const gl_function_table table = fake_table();
        vertex_stream stream = create_vertex_stream(table).value();
        triangle_batch batch;
        fill(batch, 3, false);
        const auto sent = upload_batch(table, stream, technique, batch);
        GLINTFX_CHECK(sent.has_value());
        const std::size_t vertex_bytes = batch.vertices().size() * sizeof(batch_vertex);
        const std::size_t index_bytes = batch.indices().size() * sizeof(std::uint32_t);
        GLINTFX_CHECK_EQ(vertex_bytes, std::size_t{432});
        GLINTFX_CHECK_EQ(index_bytes, std::size_t{72});
        GLINTFX_CHECK(bytes_equal(gl_state.storage[stream.vertex_buffer], batch.vertices().data(),
                                  vertex_bytes));
        GLINTFX_CHECK(bytes_equal(gl_state.storage[stream.index_buffer], batch.indices().data(),
                                  index_bytes));
        GLINTFX_CHECK(stream.vertex_capacity_bytes >= vertex_bytes);
        GLINTFX_CHECK(stream.index_capacity_bytes >= index_bytes);
        if (technique == vertex_upload_technique::orphan_and_sub_data) {
            GLINTFX_CHECK_EQ(gl_state.orphan_calls[stream.vertex_buffer], 1);
            GLINTFX_CHECK_EQ(gl_state.orphan_calls[stream.index_buffer], 1);
            GLINTFX_CHECK_EQ(gl_state.map_calls[stream.vertex_buffer], 0);
        } else {
            GLINTFX_CHECK_EQ(gl_state.map_calls[stream.vertex_buffer], 1);
            GLINTFX_CHECK_EQ(gl_state.map_calls[stream.index_buffer], 1);
            GLINTFX_CHECK_EQ(gl_state.unmap_calls[stream.vertex_buffer], 1);
            GLINTFX_CHECK_EQ(gl_state.unmap_calls[stream.index_buffer], 1);
            // the mapping asks for WRITE and INVALIDATE_BUFFER, and nothing that reads
            GLINTFX_CHECK_EQ(gl_state.last_map_access[stream.vertex_buffer],
                             k_map_write_bit | k_map_invalidate_buffer_bit);
        }
    }
}

// The orphan technique orphans on EVERY upload (that is the point of it); the storage grows when
// the batch no longer fits and never shrinks.
GLINTFX_TEST(vertex_stream_growth_doubles_and_never_shrinks) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    triangle_batch small;
    fill(small, 1, false);
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, small)
                      .has_value());
    const std::size_t small_capacity = stream.vertex_capacity_bytes;
    GLINTFX_CHECK(small_capacity >= std::size_t{144});
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, small)
                      .has_value());
    GLINTFX_CHECK_EQ(gl_state.orphan_calls[stream.vertex_buffer], 2);
    GLINTFX_CHECK_EQ(stream.vertex_capacity_bytes, small_capacity);

    triangle_batch big;
    fill(big, 200, false);
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, big)
                      .has_value());
    GLINTFX_CHECK(stream.vertex_capacity_bytes >= std::size_t{28800});
    GLINTFX_CHECK(bytes_equal(gl_state.storage[stream.vertex_buffer], big.vertices().data(),
                              big.vertices().size() * sizeof(batch_vertex)));
    const std::size_t big_capacity = stream.vertex_capacity_bytes;
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, small)
                      .has_value());
    GLINTFX_CHECK_EQ(stream.vertex_capacity_bytes, big_capacity);

    // Growth DOUBLES: from a capacity of 2 quads (288 bytes), a batch of 3 quads (432 bytes) asks
    // for 576, not for the exact 432 (an exact fit would reallocate on every piece added).
    reset();
    const gl_function_table table2 = fake_table();
    vertex_stream doubling = create_vertex_stream(table2).value();
    triangle_batch two;
    fill(two, 2, false);
    GLINTFX_CHECK(upload_batch(table2, doubling, vertex_upload_technique::orphan_and_sub_data, two)
                      .has_value());
    GLINTFX_CHECK_EQ(doubling.vertex_capacity_bytes, std::size_t{288});
    triangle_batch three;
    fill(three, 3, false);
    GLINTFX_CHECK(
        upload_batch(table2, doubling, vertex_upload_technique::orphan_and_sub_data, three)
            .has_value());
    GLINTFX_CHECK_EQ(doubling.vertex_capacity_bytes, std::size_t{576});
}

GLINTFX_TEST(vertex_stream_an_empty_batch_sends_nothing_and_calls_no_gl_function) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    const int calls_before = gl_state.gl_calls;
    triangle_batch empty;
    for (const vertex_upload_technique technique :
         {vertex_upload_technique::orphan_and_sub_data,
          vertex_upload_technique::map_range_invalidate}) {
        GLINTFX_CHECK(upload_batch(table, stream, technique, empty).has_value());
    }
    GLINTFX_CHECK_EQ(gl_state.gl_calls, calls_before);
    GLINTFX_CHECK_EQ(draw_batch(table, empty, k_uniforms).value().calls, std::uint64_t{0});
    GLINTFX_CHECK_EQ(gl_state.draws.size(), std::size_t{0});
}

GLINTFX_TEST(vertex_stream_upload_failures_carry_the_token_of_the_step) {
    // (a) a GL error raised while the vertex buffer was sent: out_of_memory maps to out_of_memory
    // and any
    //     other code to platform_failure; the token is vertex_upload and the GL code rides in
    //     os_error_code
    for (const vertex_upload_technique technique :
         {vertex_upload_technique::orphan_and_sub_data,
          vertex_upload_technique::map_range_invalidate}) {
        for (const GLenum raised : {GLenum{0x0505}, GLenum{0x0502}}) {
            reset();
            const gl_function_table table = fake_table();
            vertex_stream stream = create_vertex_stream(table).value();
            triangle_batch batch;
            fill(batch, 2, false);
            gl_state.buffer_data_calls = 0;
            gl_state.error_from_first_buffer_data = raised;
            const auto failed = upload_batch(table, stream, technique, batch);
            GLINTFX_CHECK(failed.has_error());
            GLINTFX_CHECK(failed.err().code() == (raised == 0x0505
                                                      ? gltfx_err_code::out_of_memory
                                                      : gltfx_err_code::platform_failure));
            GLINTFX_CHECK(failed.err().rejected_value() == "vertex_upload");
            GLINTFX_CHECK_EQ(failed.err().os_error_code(), static_cast<std::int64_t>(raised));
        }
    }
    // (a2) the same for the INDEX buffer: its own token, index_upload
    {
        reset();
        const gl_function_table table = fake_table();
        vertex_stream stream = create_vertex_stream(table).value();
        triangle_batch batch;
        fill(batch, 2, false);
        gl_state.buffer_data_calls = 0;
        gl_state.error_from_second_buffer_data = 0x0502; // GL_INVALID_OPERATION
        const auto failed =
            upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch);
        GLINTFX_CHECK(failed.has_error());
        GLINTFX_CHECK(failed.err().code() == gltfx_err_code::platform_failure);
        GLINTFX_CHECK(failed.err().rejected_value() == "index_upload");
        GLINTFX_CHECK_EQ(failed.err().os_error_code(), std::int64_t{0x0502});
    }
    // (a3) a queue holding BOTH an ordinary error and out-of-memory is out_of_memory (the worse one
    // wins),
    //      whichever comes first
    {
        reset();
        const gl_function_table table = fake_table();
        vertex_stream stream = create_vertex_stream(table).value();
        triangle_batch batch;
        fill(batch, 2, false);
        gl_state.buffer_data_calls = 0;
        gl_state.error_from_first_buffer_data = 0x0502;
        gl_state.also_out_of_memory_from_first_buffer_data = true;
        const auto failed =
            upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch);
        GLINTFX_CHECK(failed.has_error());
        GLINTFX_CHECK(failed.err().code() == gltfx_err_code::out_of_memory);
        GLINTFX_CHECK_EQ(failed.err().os_error_code(), std::int64_t{0x0505});
    }
    // (b) a mapping that came back null
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    triangle_batch batch;
    fill(batch, 2, false);
    gl_state.map_returns_null = true;
    const auto null_map =
        upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, batch);
    GLINTFX_CHECK(null_map.has_error());
    GLINTFX_CHECK(null_map.err().rejected_value() == "vertex_upload");
    GLINTFX_CHECK_EQ(null_map.err().os_error_code(), std::int64_t{0}); // no GL error: no GL code
    GLINTFX_CHECK_EQ(gl_state.unmap_calls[stream.vertex_buffer], 0);   // nothing to unmap
    // (c) a storage the driver says was corrupted (glUnmapBuffer answers false)
    reset();
    const gl_function_table table2 = fake_table();
    vertex_stream stream2 = create_vertex_stream(table2).value();
    gl_state.unmap_reports_corruption = true;
    const auto corrupted =
        upload_batch(table2, stream2, vertex_upload_technique::map_range_invalidate, batch);
    GLINTFX_CHECK(corrupted.has_error());
    GLINTFX_CHECK(corrupted.err().code() == gltfx_err_code::platform_failure);
    GLINTFX_CHECK(corrupted.err().rejected_value() == "vertex_upload");
}

// Draw: one call per RUN, in order, with the offset of the run's first index in bytes.
GLINTFX_TEST(vertex_stream_draws_one_call_per_run_with_the_run_offsets) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    fill(batch, 5, true); // states alternate a b a b a: five runs of one piece
    GLINTFX_CHECK_EQ(batch.runs().size(), std::size_t{5});
    GLINTFX_CHECK_EQ(draw_batch(table, batch, k_uniforms).value().calls, std::uint64_t{5});
    GLINTFX_CHECK_EQ(gl_state.draws.size(), std::size_t{5});
    for (std::size_t i = 0; i < 5; ++i) {
        GLINTFX_CHECK_EQ(gl_state.draws[i].mode, k_triangles);
        GLINTFX_CHECK_EQ(gl_state.draws[i].type, k_unsigned_int);
        GLINTFX_CHECK_EQ(gl_state.draws[i].count, 6);
        GLINTFX_CHECK_EQ(gl_state.draws[i].offset, std::uintptr_t{i * 6 * 4});
    }

    reset();
    const gl_function_table table2 = fake_table();
    triangle_batch merged;
    fill(merged, 4, false); // one state: ONE run of 24 indices
    GLINTFX_CHECK_EQ(draw_batch(table2, merged, k_uniforms).value().calls, std::uint64_t{1});
    GLINTFX_CHECK_EQ(gl_state.draws[0].count, 24);
    GLINTFX_CHECK_EQ(gl_state.draws[0].offset, std::uintptr_t{0});
}

GLINTFX_TEST(vertex_stream_destroy_deletes_the_three_objects_and_is_harmless_on_an_empty_one) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    destroy_vertex_stream(table, stream);
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_deleted, 1);
    GLINTFX_CHECK_EQ(gl_state.buffers_deleted, 2);
    GLINTFX_CHECK_EQ(stream.vertex_array, GLuint{0});
    GLINTFX_CHECK_EQ(stream.vertex_capacity_bytes, std::size_t{0});
    const int calls = gl_state.gl_calls;
    destroy_vertex_stream(table, stream);
    GLINTFX_CHECK_EQ(gl_state.gl_calls, calls);
    std::println(
        "vertex_stream_test: layout, duas tecnicas, falhas e chamadas de desenho conferidos");
}

// D-B3c-2: what the CONSUMER left in the GL error queue is drained on entry, SAID in the log (the
// event draw2d_prior_gl_error, severity warn, the unsigned field gl_error), and never blamed on us.
GLINTFX_TEST(vertex_stream_the_consumers_prior_errors_are_drained_said_and_not_ours) {
    for (const bool at_upload : {false, true}) {
        reset();
        arm_log();
        const gl_function_table table = fake_table();
        vertex_stream stream;
        if (at_upload) {
            stream = create_vertex_stream(table).value();
            captured.clear();
        }
        gl_state.error_queue = {0x0500,
                                0x0502}; // GL_INVALID_ENUM, GL_INVALID_OPERATION: the consumer's
        if (at_upload) {
            triangle_batch batch;
            fill(batch, 1, false);
            const auto sent =
                upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch);
            GLINTFX_CHECK(sent.has_value()); // their errors are not our failure
        } else {
            const auto created = create_vertex_stream(table);
            GLINTFX_CHECK(created.has_value());
        }
        GLINTFX_CHECK_EQ(captured.size(), std::size_t{2});
        if (captured.size() == 2) {
            GLINTFX_CHECK(captured[0].name == "draw2d_prior_gl_error");
            GLINTFX_CHECK(captured[0].category == "draw2d");
            GLINTFX_CHECK(captured[0].severity == gltfx_log_severity::warn);
            GLINTFX_CHECK(captured[0].field_name == "gl_error");
            GLINTFX_CHECK_EQ(captured[0].field_value, std::uint64_t{0x0500});
            GLINTFX_CHECK_EQ(captured[1].field_value, std::uint64_t{0x0502});
        }
        GLINTFX_CHECK(gl_state.error_queue.empty()); // and the queue is empty for whoever asks next
        disarm_log();
    }
}

// The drain stops at the limit when the GL never empties its queue (a broken GL): 16 reads, 16
// events, and the operation then fails as ours (the queue is still not empty afterwards).
GLINTFX_TEST(vertex_stream_the_drain_stops_at_the_limit_when_the_queue_never_empties) {
    reset();
    arm_log();
    gl_state.endless_error = 0x0500;
    const gl_function_table table = fake_table();
    const auto created = create_vertex_stream(table);
    GLINTFX_CHECK(created.has_error());
    GLINTFX_CHECK_EQ(captured.size(), std::size_t{16});
    // 16 reads to drain + at most 16 to check the operation: bounded, never a loop that does not
    // end
    GLINTFX_CHECK(gl_state.get_error_calls <= 32);
    disarm_log();
}

// An empty queue says nothing: no event on the ordinary path.
GLINTFX_TEST(vertex_stream_a_clean_queue_emits_no_event) {
    reset();
    arm_log();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    triangle_batch batch;
    fill(batch, 2, false);
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch)
                      .has_value());
    GLINTFX_CHECK_EQ(captured.size(), std::size_t{0});
    disarm_log();
}

// CTO (revisao da B3c): a glBufferData that fails with OUT_OF_MEMORY must not leave a capacity the
// buffer does not have. After the failure, a batch that fits the RECORDED capacity but not the real
// store has to upload (map_range), not fail forever.
GLINTFX_TEST(vertex_stream_capacity_is_not_trusted_after_a_failed_growth) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    triangle_batch small;
    fill(small, 1, false);
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, small)
                      .has_value());
    triangle_batch big;
    fill(big, 200, false);
    gl_state.ignored_buffer_data_call = gl_state.buffer_data_calls + 1;
    const auto failed =
        upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, big);
    GLINTFX_CHECK(failed.has_error());
    GLINTFX_CHECK(failed.has_error() && failed.err().code() == gltfx_err_code::out_of_memory);
    triangle_batch medium;
    fill(medium, 20, false);
    const auto after =
        upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, medium);
    GLINTFX_CHECK(after.has_value());
    GLINTFX_CHECK(bytes_equal(gl_state.storage[stream.vertex_buffer], medium.vertices().data(),
                              medium.vertices().size() * sizeof(batch_vertex)));
}

// D-B3c-2 / E4: the GL errors the draw calls left are read and mapped, with the token "draw" and
// the GL code in os_error_code(); an empty batch reads nothing.
GLINTFX_TEST(vertex_stream_draw_reads_the_gl_errors_and_maps_them_with_the_token_draw) {
    for (const GLenum raised : {GLenum{0x0505}, GLenum{0x0502}}) {
        reset();
        const gl_function_table table = fake_table();
        triangle_batch batch;
        fill(batch, 3, false);
        gl_state.error_from_draw = raised;
        const auto failed = draw_batch(table, batch, k_uniforms);
        GLINTFX_CHECK(failed.has_error());
        GLINTFX_CHECK(failed.err().code() == (raised == 0x0505 ? gltfx_err_code::out_of_memory
                                                               : gltfx_err_code::platform_failure));
        GLINTFX_CHECK(failed.err().rejected_value() == "draw");
        GLINTFX_CHECK_EQ(failed.err().os_error_code(), static_cast<std::int64_t>(raised));
        GLINTFX_CHECK_EQ(gl_state.draws.size(), std::size_t{1}); // the call WAS made
    }
    reset();
    const gl_function_table table = fake_table();
    triangle_batch empty;
    gl_state.error_from_draw = 0x0502; // would be raised by a draw: there is none
    const auto nothing = draw_batch(table, empty, k_uniforms);
    GLINTFX_CHECK(nothing.has_value());
    GLINTFX_CHECK_EQ(gl_state.get_error_calls, 0); // and nothing was read
}

// The twin for the INDEX buffer (L-17): its growth fails with OUT_OF_MEMORY while the vertex
// buffer's succeeded; the next batch that fits the recorded index capacity must still upload.
GLINTFX_TEST(vertex_stream_index_capacity_is_not_trusted_after_a_failed_growth) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    triangle_batch small;
    fill(small, 1, false);
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, small)
                      .has_value());
    triangle_batch big;
    fill(big, 200, false);
    gl_state.ignored_buffer_data_call = gl_state.buffer_data_calls + 2; // the index glBufferData
    const auto failed =
        upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, big);
    GLINTFX_CHECK(failed.has_error() && failed.err().code() == gltfx_err_code::out_of_memory &&
                  failed.err().rejected_value() == "index_upload");
    triangle_batch medium;
    fill(medium, 20, false);
    const auto after =
        upload_batch(table, stream, vertex_upload_technique::map_range_invalidate, medium);
    GLINTFX_CHECK(after.has_value());
    GLINTFX_CHECK(bytes_equal(gl_state.storage[stream.index_buffer], medium.indices().data(),
                              medium.indices().size() * sizeof(std::uint32_t)));
}

// R2D-TEXTURE T4b-B1 (D-W8-471, D-W8-473): before the draw call of a run whose texture differs from
// the one bound, the texture is bound to unit 0 and u_textured set to 1; each such change is one
// switch. Textures 2, 9, 2, 9, 2 are five runs and five switches, each bind before its draw.
GLINTFX_TEST(vertex_stream_a_texture_is_bound_before_the_draw_of_its_run_and_counted) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    fill(batch, 5, true); // textures 2 9 2 9 2
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value());
    GLINTFX_CHECK_EQ(counts.value().calls, std::uint64_t{5});
    GLINTFX_CHECK_EQ(counts.value().texture_switches, std::uint64_t{5});
    GLINTFX_CHECK_EQ(gl_state.sequence.size(), std::size_t{15});
    const std::array<std::int64_t, 5> textures{2, 9, 2, 9, 2};
    int in_order = 0;
    for (std::size_t run = 0; run < 5; ++run) {
        const texture_event &bind = gl_state.sequence[run * 3];
        const texture_event &uniform = gl_state.sequence[(run * 3) + 1];
        const texture_event &draw = gl_state.sequence[(run * 3) + 2];
        in_order += bind.kind == 'B' && bind.first == k_texture_2d &&
                            bind.second == textures[run] && uniform.kind == 'U' &&
                            uniform.first == k_textured_location && uniform.second == 1 &&
                            draw.kind == 'D'
                        ? 1
                        : 0;
    }
    GLINTFX_CHECK_EQ(in_order, 5);
}

// A run with NO texture first binds nothing (every flush starts with none bound and u_textured at
// 0); a return to no texture binds 0 and sets u_textured to 0, and counts; two runs with the same
// texture (here none, split by the program) bind nothing between them.
GLINTFX_TEST(vertex_stream_no_texture_first_binds_nothing_and_a_return_to_none_counts) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(square_at(0, 0, 1), k_red, batch_state{1, 0, 0}));
    GLINTFX_CHECK(batch.add_quad(square_at(1, 0, 1), k_red, batch_state{1, 5, 0}));
    GLINTFX_CHECK(batch.add_quad(square_at(2, 0, 1), k_red, batch_state{1, 0, 0}));
    GLINTFX_CHECK(batch.add_quad(square_at(3, 0, 1), k_red, batch_state{2, 0, 0}));
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value());
    GLINTFX_CHECK_EQ(counts.value().calls, std::uint64_t{4});
    GLINTFX_CHECK_EQ(counts.value().texture_switches, std::uint64_t{2});
    const std::array<char, 8> kinds{'D', 'B', 'U', 'D', 'B', 'U', 'D', 'D'};
    GLINTFX_CHECK_EQ(gl_state.sequence.size(), kinds.size());
    int matching = 0;
    for (std::size_t i = 0; i < kinds.size() && i < gl_state.sequence.size(); ++i) {
        matching += gl_state.sequence[i].kind == kinds[i] ? 1 : 0;
    }
    GLINTFX_CHECK_EQ(matching, 8);
    GLINTFX_CHECK(gl_state.sequence.size() == 8 && gl_state.sequence[1].second == 5 &&
                  gl_state.sequence[2].second == 1 && gl_state.sequence[4].second == 0 &&
                  gl_state.sequence[5].second == 0);
}

// T4b-B1-fix1 (D-W8-505): bind_run_texture binds only when the texture CHANGES. Two runs with the
// same texture, split by the program, bind it once: one switch, and no second glBindTexture.
GLINTFX_TEST(vertex_stream_the_same_texture_in_two_runs_is_bound_once) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(square_at(0, 0, 1), k_red, batch_state{1, 5, 0}));
    GLINTFX_CHECK(batch.add_quad(square_at(1, 0, 1), k_red, batch_state{2, 5, 0}));
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value());
    GLINTFX_CHECK(counts.has_value() && counts.value().calls == 2U &&
                  counts.value().texture_switches == 1U);
    int binds = 0;
    for (const texture_event &event : gl_state.sequence) {
        binds += event.kind == 'B' ? 1 : 0;
    }
    GLINTFX_CHECK_EQ(binds, 1);
}

namespace {

constexpr gltfx_rgba k_shade{0.0F, 0.0F, 0.0F, 0.5F};
constexpr batch_state k_plain_run{1, 0, 0};
constexpr batch_state k_shadow_run{1, 0, 0, glintfx::draw2d::stencil_role::shadow};

// One expected draw: stencil test, color, and (with the test on) the function and the operation,
// with the discard of the pass and the clears before it.
[[nodiscard]] bool saw(const pass_seen &got, const pass_seen &want) {
    const bool common = got.test == want.test && got.color == want.color &&
                        got.discard == want.discard && got.clears == want.clears;
    return common && (!want.test || (got.function == want.function && got.on_pass == want.on_pass));
}

[[nodiscard]] int matching(const std::vector<pass_seen> &got, const std::vector<pass_seen> &want) {
    int same = 0;
    for (std::size_t i = 0; i < want.size() && i < got.size(); ++i) {
        same += saw(got[i], want[i]) ? 1 : 0;
    }
    return got.size() == want.size() ? same : -1;
}

} // namespace

// R2D-SPRITE-SHADE H3b (the audit, sec. 4.2): the stencil costs nothing until the first shadow of
// the segment. A batch of five ordinary runs calls no stencil function, sets no u_stencil_discard
// and draws every run with the test off and the color on. A GUARD of what was already so: it
// passes in the red tree too, and dies by the mutant that sets every pass again.
GLINTFX_TEST(vertex_stream_a_batch_with_no_shadow_calls_no_stencil_function) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    fill(batch, 5, true);
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value() && counts.value().calls == 5U);
    GLINTFX_CHECK_EQ(counts.value().shadow_segments, std::uint64_t{0});
    GLINTFX_CHECK_EQ(gl_state.stencil_calls, 0);
    GLINTFX_CHECK_EQ(matching(gl_state.seen, std::vector<pass_seen>(5, pass_seen{})), 5);
}

// R2D-SPRITE-SHADE H3b: one batch is one segment, and each run is drawn with the passes of
// shadow_group.hpp, in order. Runs ordinary A, shadow S1, ordinary B, shadow S2 are five draw
// calls: A plain; the stencil cleared ONCE, then S1 marking (EQUAL, INCR, color on, discard 1); B
// plain (discard 0), then B releasing (ALWAYS, ZERO, color OFF, discard 2); S2 marking, keeping the
// marks (no second clear).
GLINTFX_TEST(vertex_stream_each_run_is_drawn_with_the_stencil_passes_of_its_segment) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(square_at(0, 0, 1), k_red, k_plain_run));
    GLINTFX_CHECK(batch.add_quad(square_at(1, 0, 1), k_shade, k_shadow_run));
    GLINTFX_CHECK(batch.add_quad(square_at(2, 0, 1), k_red, k_plain_run));
    GLINTFX_CHECK(batch.add_quad(square_at(3, 0, 1), k_shade, k_shadow_run));
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value() && counts.value().calls == 5U);
    GLINTFX_CHECK_EQ(counts.value().shadow_segments, std::uint64_t{1}); // two shadows, one segment
    const pass_seen mark{true, true, k_equal, k_incr, 1, 1};
    const std::vector<pass_seen> want{pass_seen{}, mark,
                                      pass_seen{false, true, k_always, k_keep, 0, 1},
                                      pass_seen{true, false, k_always, k_zero, 2, 1}, mark};
    GLINTFX_CHECK_EQ(matching(gl_state.seen, want), 5);
    GLINTFX_CHECK_EQ(gl_state.stencil_clears, 1);
}

// R2D-SPRITE-SHADE H3b-3: a shadow run with a texture is a silhouette, u_textured 2. A textured
// run, the silhouette of the SAME texture and the textured run again are one bind and one texture
// switch, and the value goes 1, 2, 1, before each draw; the third run also releases, with the value
// it set.
GLINTFX_TEST(vertex_stream_a_silhouette_sets_its_value_and_is_not_a_texture_switch) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    const batch_state textured{1, 5, 0};
    const batch_state silhouette{1, 5, 0, glintfx::draw2d::stencil_role::shadow};
    GLINTFX_CHECK(batch.add_quad(square_at(0, 0, 1), k_red, textured));
    GLINTFX_CHECK(batch.add_quad(square_at(1, 0, 1), k_shade, silhouette));
    GLINTFX_CHECK(batch.add_quad(square_at(2, 0, 1), k_red, textured));
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value() && counts.value().calls == 4U);
    GLINTFX_CHECK_EQ(counts.value().texture_switches, std::uint64_t{1});
    std::string kinds;
    std::vector<std::int64_t> values;
    for (const texture_event &event : gl_state.sequence) {
        kinds.push_back(event.kind);
        if (event.kind == 'U') {
            values.push_back(event.second);
        }
    }
    GLINTFX_CHECK_EQ(kinds, std::string("BUDUDUDD"));
    GLINTFX_CHECK((values == std::vector<std::int64_t>{1, 2, 1}));
}

// R2D-TEXTURE-FILTER-PIXELART (D-WP1-0263): a pixel_art texture is its own run from a linear one
// of the same texture, binds nothing new (same texture), and sets u_textured 3; its silhouette sets
// 4. Order: linear, pixel_art, pixel_art silhouette, so the value goes 1, 3, 4.
GLINTFX_TEST(vertex_stream_a_pixel_art_run_is_its_own_run_with_values_3_and_4) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    const batch_state linear{1, 5, 0};
    const batch_state pixel_art{1, 5, 0, glintfx::draw2d::stencil_role::ordinary, true};
    const batch_state pixel_art_silhouette{1, 5, 0, glintfx::draw2d::stencil_role::shadow, true};
    GLINTFX_CHECK(batch.add_quad(square_at(0, 0, 1), k_red, linear));
    GLINTFX_CHECK(batch.add_quad(square_at(1, 0, 1), k_red, pixel_art));
    GLINTFX_CHECK(batch.add_quad(square_at(2, 0, 1), k_shade, pixel_art_silhouette));
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value() && counts.value().calls == 3U);
    GLINTFX_CHECK_EQ(counts.value().texture_switches, std::uint64_t{1});
    std::string kinds;
    std::vector<std::int64_t> values;
    for (const texture_event &event : gl_state.sequence) {
        kinds.push_back(event.kind);
        if (event.kind == 'U') {
            values.push_back(event.second);
        }
    }
    GLINTFX_CHECK_EQ(kinds, std::string("BUDUDUD"));
    GLINTFX_CHECK((values == std::vector<std::int64_t>{1, 3, 4}));
}

// R2D-TEXTURE-FILTER-PIXELART (D-WP1-0263): two pixel_art quads of the same texture are ONE run,
// with u_textured 3.
GLINTFX_TEST(vertex_stream_two_pixel_art_quads_of_one_texture_are_one_run) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    const batch_state pixel_art{1, 5, 0, glintfx::draw2d::stencil_role::ordinary, true};
    GLINTFX_CHECK(batch.add_quad(square_at(0, 0, 1), k_red, pixel_art));
    GLINTFX_CHECK(batch.add_quad(square_at(1, 0, 1), k_red, pixel_art));
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value() && counts.value().calls == 1U);
    GLINTFX_CHECK_EQ(counts.value().texture_switches, std::uint64_t{1});
    std::vector<std::int64_t> values;
    for (const texture_event &event : gl_state.sequence) {
        if (event.kind == 'U') {
            values.push_back(event.second);
        }
    }
    GLINTFX_CHECK((values == std::vector<std::int64_t>{3}));
}

// R2D-TEXTURE-FILTER-PIXELART (D-WP1-0263): a pixel_art TRIANGLE piece sets u_textured 3. The hop
// from the piece to the batch (gl_frame_output.cpp) is proved only by the pixel cells.
GLINTFX_TEST(vertex_stream_a_pixel_art_triangle_piece_sets_value_3) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    const std::array<glintfx::draw2d::colored_pixel_vertex, 3> vertices{
        {{{0.0F, 0.0F}, k_red}, {{1.0F, 0.0F}, k_red}, {{0.0F, 1.0F}, k_red}}};
    const std::array<glintfx::draw2d::triangle_texture_read, 3> reads{
        {{0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, 1.0F}}};
    const batch_state pixel_art{1, 5, 0, glintfx::draw2d::stencil_role::ordinary, true};
    GLINTFX_CHECK(batch.add_textured_triangles(
        glintfx::draw2d::textured_triangles{vertices, reads, {}}, pixel_art));
    const auto counts = draw_batch(table, batch, k_uniforms);
    GLINTFX_CHECK(counts.has_value() && counts.value().calls == 1U);
    std::vector<std::int64_t> values;
    for (const texture_event &event : gl_state.sequence) {
        if (event.kind == 'U') {
            values.push_back(event.second);
        }
    }
    GLINTFX_CHECK((values == std::vector<std::int64_t>{3}));
}

// R2D-SPRITE-SHADE H3b: every draw_batch() call starts a new segment, with no shadow come: two
// shadow runs in a row (two textures) clear the stencil once, and the same batch drawn again (the
// next flush; the caller sets the state and u_stencil_discard back first) clears it again.
GLINTFX_TEST(vertex_stream_every_draw_batch_starts_a_new_segment) {
    reset();
    const gl_function_table table = fake_table();
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(square_at(0, 0, 1), k_shade, k_shadow_run));
    GLINTFX_CHECK(batch.add_quad(square_at(1, 0, 1), k_shade,
                                 batch_state{1, 5, 0, glintfx::draw2d::stencil_role::shadow}));
    GLINTFX_CHECK(draw_batch(table, batch, k_uniforms).has_value());
    GLINTFX_CHECK_EQ(gl_state.stencil_clears, 1);
    gl_state.stencil_test = false;
    gl_state.color = true;
    gl_state.stencil_discard = 0;
    GLINTFX_CHECK(draw_batch(table, batch, k_uniforms).has_value());
    GLINTFX_CHECK_EQ(gl_state.stencil_clears, 2);
    const pass_seen first{true, true, k_equal, k_incr, 1, 1};
    const pass_seen again{true, true, k_equal, k_incr, 1, 2};
    GLINTFX_CHECK_EQ(matching(gl_state.seen, std::vector<pass_seen>{first, first, again, again}),
                     4);
}

// ---- N5a: the second array and buffer of the stream, and the draw of each buffer's runs ---------

namespace {
using glintfx::draw2d::frame_limits;
using glintfx::draw2d::frame_quad;
using glintfx::draw2d::triangle_batch;

constexpr batch_state k_common_state{10, 1, 1};
constexpr batch_state k_frame_state{20, 1, 1};

[[nodiscard]] frame_quad frame_tile_at(float x) {
    frame_quad quad;
    quad.corners =
        quad_corners_pixel{gltfx_vec2_screen{x, 0.0F}, gltfx_vec2_screen{x + 2.0F, 0.0F},
                           gltfx_vec2_screen{x + 2.0F, 2.0F}, gltfx_vec2_screen{x, 2.0F}};
    quad.color = gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F};
    quad.limits = frame_limits{0.0F, 0.0F, 1.0F, 1.0F};
    return quad;
}

[[nodiscard]] quad_corners_pixel common_square(float x) {
    return quad_corners_pixel{gltfx_vec2_screen{x, 0.0F}, gltfx_vec2_screen{x + 2.0F, 0.0F},
                              gltfx_vec2_screen{x + 2.0F, 2.0F}, gltfx_vec2_screen{x, 2.0F}};
}
} // namespace

// A1 and A2 (GL): the common array keeps its four attributes at stride 36; the frame array has the
// same four at stride 52 and the fifth, the limits, with 4 components at offset 36.
GLINTFX_TEST(vertex_stream_frame_array_describes_52_bytes_and_the_limits_at_36) {
    reset();
    const gl_function_table table = fake_table();
    auto made = create_vertex_stream(table);
    GLINTFX_CHECK(made.has_value());
    vertex_stream stream = made.value();
    GLINTFX_CHECK_EQ(gl_state.attribs.size(), std::size_t{4});
    for (const attrib_call &call : gl_state.attribs) {
        GLINTFX_CHECK_EQ(call.stride, GLsizei{36});
    }
    GLINTFX_CHECK(create_frame_array(table, stream).has_value());
    GLINTFX_CHECK(stream.frame_vertex_array != 0);
    GLINTFX_CHECK(stream.frame_vertex_buffer != 0);
    std::size_t at_52 = 0;
    for (std::size_t i = 4; i < gl_state.attribs.size(); ++i) {
        const attrib_call &call = gl_state.attribs[i];
        GLINTFX_CHECK_EQ(call.stride, GLsizei{52});
        ++at_52;
        if (call.index == 4) {
            GLINTFX_CHECK_EQ(call.size, GLint{4});
            GLINTFX_CHECK(call.offset == 36U);
        }
        if (call.index == 3) {
            GLINTFX_CHECK(call.offset == 32U);
        }
    }
    GLINTFX_CHECK_EQ(at_52, std::size_t{5});
    GLINTFX_CHECK(std::find(gl_state.enabled_attribs.begin(), gl_state.enabled_attribs.end(), 4U) !=
                  gl_state.enabled_attribs.end());
    destroy_vertex_stream(table, stream);
}

// A11 (GL): a batch with no frame sends nothing to the frame buffer, and maps nothing there.
GLINTFX_TEST(vertex_stream_a_batch_with_no_frame_sends_nothing_to_the_second_buffer) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    GLINTFX_CHECK(create_frame_array(table, stream).has_value());
    triangle_batch batch;
    GLINTFX_CHECK(
        batch.add_quad(common_square(0.0F), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, k_common_state));
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch)
                      .has_value());
    GLINTFX_CHECK_EQ(gl_state.sub_bytes[stream.frame_vertex_buffer], GLsizeiptr{0});
    GLINTFX_CHECK_EQ(gl_state.map_calls[stream.frame_vertex_buffer], 0);
    GLINTFX_CHECK_EQ(gl_state.orphan_calls[stream.frame_vertex_buffer], 0);
    GLINTFX_CHECK_EQ(gl_state.sub_bytes[stream.vertex_buffer], 4 * GLsizeiptr{36});
    destroy_vertex_stream(table, stream);
}

// A12 (GL): two frames of three tiles, with the batch cleared between them, send the same 624 bytes
// (3 tiles x 4 vertices x 52) to the frame buffer each time. Without the clear the second send is
// 1248 bytes (the mutant that keeps the second buffer on clear()).
GLINTFX_TEST(vertex_stream_two_frames_of_three_tiles_send_624_bytes_each_time) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    GLINTFX_CHECK(create_frame_array(table, stream).has_value());
    const std::array<frame_quad, 3> tiles{frame_tile_at(0.0F), frame_tile_at(3.0F),
                                          frame_tile_at(6.0F)};
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_frame_quads(tiles, k_frame_state));
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch)
                      .has_value());
    const GLsizeiptr first = gl_state.sub_bytes[stream.frame_vertex_buffer];
    GLINTFX_CHECK_EQ(first, GLsizeiptr{624});
    batch.clear();
    GLINTFX_CHECK(batch.add_frame_quads(tiles, k_frame_state));
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch)
                      .has_value());
    GLINTFX_CHECK_EQ(gl_state.sub_bytes[stream.frame_vertex_buffer] - first, GLsizeiptr{624});
    destroy_vertex_stream(table, stream);
}

// A5 and A3 (GL): a common run draws with the common program and array, a frame run with the frame
// program and array, and the common run after it with the common ones again. Mutant (i) binds the
// frame program on the common runs and fails the first and last checks.
GLINTFX_TEST(vertex_stream_each_run_draws_with_the_program_and_array_of_its_buffer) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    GLINTFX_CHECK(create_frame_array(table, stream).has_value());
    triangle_batch batch;
    GLINTFX_CHECK(
        batch.add_quad(common_square(0.0F), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, k_common_state));
    const std::array<frame_quad, 1> tile{frame_tile_at(4.0F)};
    GLINTFX_CHECK(batch.add_frame_quads(tile, k_frame_state));
    GLINTFX_CHECK(
        batch.add_quad(common_square(8.0F), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, k_common_state));
    GLINTFX_CHECK(upload_batch(table, stream, vertex_upload_technique::orphan_and_sub_data, batch)
                      .has_value());
    gl_state.bound_program = k_common_state.program;   // what set_gl_state_for_drawing() leaves
    gl_state.bound_vertex_array = stream.vertex_array; // the caller binds the common array first
    gl_state.program_binds.clear();
    gl_state.programs_at_draw.clear();
    gl_state.arrays_at_draw.clear();
    const glintfx::draw2d::batch_uniforms uniforms{-1,
                                                   -1,
                                                   -1,
                                                   -1,
                                                   k_common_state.program,
                                                   k_frame_state.program,
                                                   stream.vertex_array,
                                                   stream.frame_vertex_array};
    GLINTFX_CHECK(draw_batch(table, batch, uniforms).has_value());
    GLINTFX_CHECK_EQ(gl_state.programs_at_draw.size(), std::size_t{3});
    GLINTFX_CHECK(gl_state.programs_at_draw[0] == k_common_state.program);
    GLINTFX_CHECK(gl_state.programs_at_draw[1] == k_frame_state.program);
    GLINTFX_CHECK(gl_state.programs_at_draw[2] == k_common_state.program);
    GLINTFX_CHECK(gl_state.arrays_at_draw[0] == stream.vertex_array);
    GLINTFX_CHECK(gl_state.arrays_at_draw[1] == stream.frame_vertex_array);
    GLINTFX_CHECK(gl_state.arrays_at_draw[2] == stream.vertex_array);
    destroy_vertex_stream(table, stream);
}

// A13 (GL): the frame array and buffer go with the stream, and a frame array refused at its buffer
// leaves no object alive.
GLINTFX_TEST(vertex_stream_frame_objects_are_deleted_with_the_stream_and_refusal_leaves_none) {
    reset();
    const gl_function_table table = fake_table();
    vertex_stream stream = create_vertex_stream(table).value();
    GLINTFX_CHECK(create_frame_array(table, stream).has_value());
    destroy_vertex_stream(table, stream);
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_created, gl_state.vertex_arrays_deleted);
    GLINTFX_CHECK_EQ(gl_state.buffers_created, gl_state.buffers_deleted);

    reset();
    vertex_stream refused = create_vertex_stream(table).value();
    gl_state.gen_buffers_fail = true;
    GLINTFX_CHECK(!create_frame_array(table, refused).has_value());
    gl_state.gen_buffers_fail = false;
    GLINTFX_CHECK_EQ(refused.frame_vertex_array, GLuint{0});
    destroy_vertex_stream(table, refused);
    GLINTFX_CHECK_EQ(gl_state.vertex_arrays_created, gl_state.vertex_arrays_deleted);
    GLINTFX_CHECK_EQ(gl_state.buffers_created, gl_state.buffers_deleted);
}

// ---- R2D-CLIP-RECT C3a: the scissor cursor of draw_batch, and the trap of the stencil clear ----
namespace {

using glintfx::draw2d::batch_uniforms;
using glintfx::draw2d::clip_stack;
using glintfx::draw2d::stencil_role;

scissor_event event(char kind, bool on, GLint x, GLint y, GLsizei w, GLsizei h) {
    return scissor_event{kind, on, x, y, w, h};
}

// Two events agree on their kind, plus what that kind carries: the box of 'S' and 'W', the test
// state of 'C' and 'W'.
bool same_event(const scissor_event &got, const scissor_event &want) {
    if (got.kind != want.kind) {
        return false;
    }
    const bool box_matters = want.kind == 'S' || want.kind == 'W';
    const bool on_matters = want.kind == 'C' || want.kind == 'W';
    if (box_matters && (got.x != want.x || got.y != want.y || got.w != want.w || got.h != want.h)) {
        return false;
    }
    return !on_matters || got.on == want.on;
}

bool same_events(const std::vector<scissor_event> &got, const std::vector<scissor_event> &want) {
    if (got.size() != want.size()) {
        return false;
    }
    for (std::size_t i = 0; i < got.size(); ++i) {
        if (!same_event(got[i], want[i])) {
            return false;
        }
    }
    return true;
}

// The clip table of these cases: one clip on a 100 x 60 surface, x 10..30 and y 5..12. Its GL box
// (origin at the bottom) is y = 60 - (5 + 7) = 48, and the index it interns is the first one, 2.
struct one_clip {
    clip_stack clips;
    std::uint32_t index = 0;
    one_clip() {
        clips.reset_frame(100, 60);
        clips.push(glintfx::gltfx_rect_screen{glintfx::gltfx_vec2_screen{10.0F, 5.0F},
                                              glintfx::gltfx_vec2_screen{20.0F, 7.0F}});
        index = clips.current_index();
    }
    batch_uniforms uniforms() {
        batch_uniforms out = k_uniforms;
        out.clips = &clips;
        out.surface_height = 60;
        return out;
    }
};

// The trap (GL-20, the stencil clear inside a clipped run): the first shadow of a segment clears
// the stencil inside its run. The clear obeys the scissor, so the test is taken OFF around it and
// back ON before the first pass; the clip is never lost, and the clear is never clipped.
void clear_of_the_stencil_runs_unscissored() {
    reset();
    const gl_function_table table = fake_table();
    one_clip fx;
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(quad_corners_pixel{}, k_red,
                                 batch_state{1, 0, 0, stencil_role::shadow, false, fx.index}));
    GLINTFX_CHECK(draw_batch(table, batch, fx.uniforms()).has_value());
    const auto &events = gl_state.scissor_events;
    GLINTFX_CHECK(events.size() >= 7);
    GLINTFX_CHECK(same_events({events.begin(), events.begin() + 5},
                              {event('S', false, 10, 48, 20, 7), event('E', true, 0, 0, 0, 0),
                               event('D', false, 0, 0, 0, 0), event('C', false, 0, 0, 0, 0),
                               event('E', true, 0, 0, 0, 0)}));
    // Every draw of the run sees the clip again, and the test is left OFF at the end of the batch.
    for (std::size_t i = 5; i + 1 < events.size(); ++i) {
        GLINTFX_CHECK(same_event(events[i], event('W', true, 10, 48, 20, 7)));
    }
    GLINTFX_CHECK(same_event(events.back(), event('D', false, 0, 0, 0, 0)));
}

// The cursor starts as "box unknown" in every batch. A planted box (0,0,1,1) with the test off
// must not be taken for the empty clip, so index 1 sends glScissor(0,0,0,0) with the test on.
void cursor_starts_unknown_and_the_empty_clip_is_sent() {
    reset();
    gl_state.box_w = 1;
    gl_state.box_h = 1;
    const gl_function_table table = fake_table();
    one_clip fx;
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(quad_corners_pixel{}, k_red,
                                 batch_state{1, 0, 0, stencil_role::ordinary, false, 1}));
    GLINTFX_CHECK(draw_batch(table, batch, fx.uniforms()).has_value());
    GLINTFX_CHECK(same_events(gl_state.scissor_events,
                              {event('S', false, 0, 0, 0, 0), event('E', true, 0, 0, 0, 0),
                               event('W', true, 0, 0, 0, 0), event('D', false, 0, 0, 0, 0)}));
}

// Two runs under the same clip (a texture change splits them) set the box ONCE.
void same_clip_sets_the_box_once() {
    reset();
    const gl_function_table table = fake_table();
    one_clip fx;
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(quad_corners_pixel{}, k_red,
                                 batch_state{1, 5, 0, stencil_role::ordinary, false, fx.index}));
    GLINTFX_CHECK(batch.add_quad(quad_corners_pixel{}, k_red,
                                 batch_state{1, 6, 0, stencil_role::ordinary, false, fx.index}));
    GLINTFX_CHECK(draw_batch(table, batch, fx.uniforms()).has_value());
    GLINTFX_CHECK(same_events(gl_state.scissor_events,
                              {event('S', false, 10, 48, 20, 7), event('E', true, 0, 0, 0, 0),
                               event('W', true, 10, 48, 20, 7), event('W', true, 10, 48, 20, 7),
                               event('D', false, 0, 0, 0, 0)}));
}

// A run under index 0 (no clip) after a clipped run turns the test OFF, with no box call.
void no_clip_after_a_clipped_run_turns_the_test_off() {
    reset();
    const gl_function_table table = fake_table();
    one_clip fx;
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(quad_corners_pixel{}, k_red,
                                 batch_state{1, 0, 0, stencil_role::ordinary, false, fx.index}));
    GLINTFX_CHECK(batch.add_quad(quad_corners_pixel{}, k_red,
                                 batch_state{1, 0, 0, stencil_role::ordinary, false, 0}));
    GLINTFX_CHECK(draw_batch(table, batch, fx.uniforms()).has_value());
    GLINTFX_CHECK(same_events(gl_state.scissor_events,
                              {event('S', false, 10, 48, 20, 7), event('E', true, 0, 0, 0, 0),
                               event('W', true, 10, 48, 20, 7), event('D', false, 0, 0, 0, 0),
                               event('W', false, 10, 48, 20, 7)}));
}

// The default path: no piece under a clip, so no scissor call and no enable at all.
void default_path_makes_no_scissor_call() {
    reset();
    const gl_function_table table = fake_table();
    one_clip fx;
    triangle_batch batch;
    GLINTFX_CHECK(batch.add_quad(quad_corners_pixel{}, k_red,
                                 batch_state{1, 0, 0, stencil_role::ordinary, false, 0}));
    GLINTFX_CHECK(draw_batch(table, batch, fx.uniforms()).has_value());
    for (const scissor_event &seen : gl_state.scissor_events) {
        GLINTFX_CHECK(seen.kind == 'W');
        GLINTFX_CHECK(!seen.on);
    }
    GLINTFX_CHECK_EQ(gl_state.scissor_events.size(), std::size_t{1});
}

} // namespace

GLINTFX_TEST(vertex_stream_clear_of_the_stencil_runs_unscissored) {
    clear_of_the_stencil_runs_unscissored();
}
GLINTFX_TEST(vertex_stream_cursor_starts_unknown_and_the_empty_clip_is_sent) {
    cursor_starts_unknown_and_the_empty_clip_is_sent();
}
GLINTFX_TEST(vertex_stream_same_clip_sets_the_box_once) { same_clip_sets_the_box_once(); }
GLINTFX_TEST(vertex_stream_no_clip_after_a_clipped_run_turns_the_test_off) {
    no_clip_after_a_clipped_run_turns_the_test_off();
}
GLINTFX_TEST(vertex_stream_default_path_makes_no_scissor_call) {
    default_path_makes_no_scissor_call();
}
