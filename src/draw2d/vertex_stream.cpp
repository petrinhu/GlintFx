// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/vertex_stream.hpp"

#include <algorithm>
#include <cstring>

#include <array>

#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/field.hpp>
#include <glintfx/core/log/severity.hpp>

#include "core/log/emit.hpp"
#include "draw2d/buffer_upload.hpp"
#include "draw2d/clip_chain_binding.hpp"
#include "draw2d/clip_chain_segment.hpp"
#include "draw2d/embedded_program.hpp"
#include "draw2d/gl_stencil_contract.hpp"
#include "draw2d/shadow_group.hpp"

namespace glintfx::draw2d {

namespace {

using render::GLbitfield;
using render::GLenum;
using render::GLsizei;
using render::GLsizeiptr;
using render::GLuint;

// The values of the vendored registry (third_party/khronos/gl.xml); the generated loader carries
// functions, not constants.
constexpr GLenum k_gl_array_buffer = 0x8892;
constexpr GLenum k_gl_element_array_buffer = 0x8893;
constexpr GLenum k_gl_float = 0x1406;
constexpr GLenum k_gl_unsigned_int = 0x1405;
constexpr GLenum k_gl_triangles = 0x0004;
constexpr GLenum k_gl_texture_2d = 0x0DE1;
constexpr GLenum k_gl_scissor_test = 0x0C11;

// The layout of batch_vertex (triangle_batch.hpp): position, texture coordinate, color, q.
constexpr GLsizei k_stride = static_cast<GLsizei>(sizeof(batch_vertex));
constexpr std::uintptr_t k_texcoord_offset = 2 * sizeof(float);
constexpr std::uintptr_t k_color_offset = 4 * sizeof(float);
constexpr std::uintptr_t k_texcoord_q_offset = 8 * sizeof(float);

// The layout of frame_vertex (N5a): the same nine floats, then the limits of the read.
constexpr GLsizei k_frame_stride = static_cast<GLsizei>(sizeof(frame_vertex));
constexpr std::uintptr_t k_frame_limits_offset = 9 * sizeof(float);

void delete_objects(const render::gl_function_table &gl, GLuint vertex_array,
                    const GLuint (&buffers)[2]) noexcept {
    if (vertex_array != 0) {
        gl.glDeleteVertexArrays(1, &vertex_array);
    }
    if (buffers[0] != 0 || buffers[1] != 0) {
        gl.glDeleteBuffers(2, buffers);
    }
}

// GL's own convention: with a buffer bound, the "pointer" of glVertexAttribPointer and of
// glDrawElements is a BYTE OFFSET into that buffer, passed as a pointer. The one place the integer
// becomes one.
[[nodiscard]] const void *buffer_offset(std::uintptr_t offset) noexcept {
    // NOLINTNEXTLINE(performance-no-int-to-ptr) reason: the GL offset-as-pointer idiom
    return reinterpret_cast<const void *>(offset);
}

void describe_attribute(const render::gl_function_table &gl, GLuint index, int components,
                        std::uintptr_t offset, GLsizei stride) noexcept {
    gl.glEnableVertexAttribArray(index);
    gl.glVertexAttribPointer(index, components, k_gl_float, 0, stride, buffer_offset(offset));
}

// The four attributes of batch_vertex on the bound array buffer (T4a-fix1, D-W8-447: taken out of
// create_vertex_stream(), which had reached 39 of the 40 lines GODS_LAWS.md GL-17 allows).
void describe_vertex_layout(const render::gl_function_table &gl) noexcept {
    describe_attribute(gl, 0, 2, 0, k_stride);
    describe_attribute(gl, 1, 2, k_texcoord_offset, k_stride);
    describe_attribute(gl, 2, 4, k_color_offset, k_stride);
    describe_attribute(gl, 3, 1, k_texcoord_q_offset, k_stride);
}

// The same four attributes at the frame stride, and the fifth: the limits of the read (N5a).
void describe_frame_layout(const render::gl_function_table &gl) noexcept {
    describe_attribute(gl, 0, 2, 0, k_frame_stride);
    describe_attribute(gl, 1, 2, k_texcoord_offset, k_frame_stride);
    describe_attribute(gl, 2, 4, k_color_offset, k_frame_stride);
    describe_attribute(gl, 3, 1, k_texcoord_q_offset, k_frame_stride);
    describe_attribute(gl, k_attribute_frame_limits, 4, k_frame_limits_offset, k_frame_stride);
}

// The frame array and buffer of a stream (N5a), deleted one by one: an id of zero is not passed.
void delete_frame_objects(const render::gl_function_table &gl, GLuint vertex_array,
                          GLuint vertex_buffer) noexcept {
    if (vertex_array != 0) {
        gl.glDeleteVertexArrays(1, &vertex_array);
    }
    if (vertex_buffer != 0) {
        gl.glDeleteBuffers(1, &vertex_buffer);
    }
}

} // namespace

gltfx_rslt<vertex_stream> create_vertex_stream(const render::gl_function_table &gl) noexcept {
    drain_prior_gl_errors(gl);
    GLuint vertex_array = 0;
    GLuint buffers[2] = {0, 0};
    gl.glGenVertexArrays(1, &vertex_array);
    gl.glGenBuffers(2, buffers);
    if (vertex_array == 0 || buffers[0] == 0 || buffers[1] == 0) {
        // Ids of zero: with an error in the queue it is that error; with none it is a lost or
        // not-current context, and glGen* allocates no storage, so it is never out_of_memory.
        const gl_errors_of_operation errors = read_gl_errors(gl);
        delete_objects(gl, vertex_array, buffers);
        return gltfx_rslt<vertex_stream>::err(
            errors.first != 0 ? error_of_step(errors, k_reject_vertex_array_create)
                              : error_without_gl_code(k_reject_vertex_array_create));
    }

    gl.glBindVertexArray(vertex_array);
    gl.glBindBuffer(k_gl_array_buffer, buffers[0]);
    describe_vertex_layout(gl);
    // The element-array binding is state OF the vertex array: binding it here ties the index buffer
    // to this array.
    gl.glBindBuffer(k_gl_element_array_buffer, buffers[1]);
    gl.glBindVertexArray(0);
    gl.glBindBuffer(k_gl_array_buffer, 0);

    const gl_errors_of_operation errors = read_gl_errors(gl);
    if (errors.first != 0) {
        delete_objects(gl, vertex_array, buffers);
        return gltfx_rslt<vertex_stream>::err(error_of_step(errors, k_reject_vertex_array_create));
    }
    vertex_stream stream;
    stream.vertex_array = vertex_array;
    stream.vertex_buffer = buffers[0];
    stream.index_buffer = buffers[1];
    return gltfx_rslt<vertex_stream>::ok(stream);
}

void destroy_vertex_stream(const render::gl_function_table &gl, vertex_stream &stream) noexcept {
    const GLuint buffers[2] = {stream.vertex_buffer, stream.index_buffer};
    delete_objects(gl, stream.vertex_array, buffers);
    delete_frame_objects(gl, stream.frame_vertex_array, stream.frame_vertex_buffer);
    stream = vertex_stream{};
}

gltfx_rslt<void> create_frame_array(const render::gl_function_table &gl,
                                    vertex_stream &stream) noexcept {
    drain_prior_gl_errors(gl);
    GLuint vertex_array = 0;
    GLuint vertex_buffer = 0;
    gl.glGenVertexArrays(1, &vertex_array);
    gl.glGenBuffers(1, &vertex_buffer);
    if (vertex_array == 0 || vertex_buffer == 0) {
        const gl_errors_of_operation errors = read_gl_errors(gl);
        delete_frame_objects(gl, vertex_array, vertex_buffer);
        return gltfx_rslt<void>::err(errors.first != 0
                                         ? error_of_step(errors, k_reject_vertex_array_create)
                                         : error_without_gl_code(k_reject_vertex_array_create));
    }
    gl.glBindVertexArray(vertex_array);
    gl.glBindBuffer(k_gl_array_buffer, vertex_buffer);
    describe_frame_layout(gl);
    // The index buffer is shared: the frame array's element binding is the stream's index buffer.
    gl.glBindBuffer(k_gl_element_array_buffer, stream.index_buffer);
    gl.glBindVertexArray(0);
    gl.glBindBuffer(k_gl_array_buffer, 0);
    const gl_errors_of_operation errors = read_gl_errors(gl);
    if (errors.first != 0) {
        delete_frame_objects(gl, vertex_array, vertex_buffer);
        return gltfx_rslt<void>::err(error_of_step(errors, k_reject_vertex_array_create));
    }
    stream.frame_vertex_array = vertex_array;
    stream.frame_vertex_buffer = vertex_buffer;
    return gltfx_rslt<void>::ok();
}

gltfx_rslt<void> upload_batch(const render::gl_function_table &gl, vertex_stream &stream,
                              vertex_upload_technique technique,
                              const triangle_batch &batch) noexcept {
    const auto vertices = batch.vertices();
    const auto indices = batch.indices();
    const auto frame_vertices = batch.frame_vertices();
    if (indices.empty()) {
        return gltfx_rslt<void>::ok(); // no piece at all: nothing is sent (a frame has indices too)
    }
    drain_prior_gl_errors(gl);
    // The array first, so the element-array binding below lands in ITS state.
    gl.glBindVertexArray(stream.vertex_array);
    if (!vertices.empty()) {
        gltfx_rslt<void> vertices_sent = upload_one_buffer(
            gl,
            buffer_upload{k_gl_array_buffer, stream.vertex_buffer, stream.vertex_capacity_bytes,
                          vertices.data(), vertices.size() * sizeof(batch_vertex)},
            technique, k_reject_vertex_upload);
        if (vertices_sent.has_error()) {
            return vertices_sent;
        }
    }
    gltfx_rslt<void> indices_sent = upload_one_buffer(
        gl,
        buffer_upload{k_gl_element_array_buffer, stream.index_buffer, stream.index_capacity_bytes,
                      indices.data(), indices.size() * sizeof(std::uint32_t)},
        technique, k_reject_index_upload);
    if (indices_sent.has_error() || frame_vertices.empty()) {
        return indices_sent; // a batch with no frame sends nothing to the second buffer (N5a, A11)
    }
    // The second buffer, only when a frame has tiles in this batch: its array, then its vertices.
    gl.glBindVertexArray(stream.frame_vertex_array);
    return upload_one_buffer(gl,
                             buffer_upload{k_gl_array_buffer, stream.frame_vertex_buffer,
                                           stream.frame_vertex_capacity_bytes,
                                           frame_vertices.data(),
                                           frame_vertices.size() * sizeof(frame_vertex)},
                             technique, k_reject_vertex_upload);
}

namespace {

// What draw_batch() carries from one run to the next for the texture: the one bound to unit 0, and
// the value u_textured holds. A silhouette and a textured piece can share a texture, so the two
// change apart: the texture only when it differs, the value when the run asks for another.
struct texture_cursor {
    std::uint32_t bound = 0;
    int textured = 0;
};

// The value of u_textured a run asks for: 0 for no texture, 1 for a textured piece, 2 for a shadow
// with a texture, which is a silhouette, and 3 and 4 for the same two sampled as pixel art
// (embedded_program.hpp, R2D-TEXTURE-FILTER-PIXELART).
[[nodiscard]] int textured_value_of(const batch_state &state) noexcept {
    if (state.texture == 0) {
        return 0;
    }
    const bool silhouette = state.stencil == stencil_role::shadow;
    if (state.pixel_art) {
        return silhouette ? 4 : 3;
    }
    return silhouette ? 2 : 1;
}

// Binds the texture of a run to unit 0 and sets u_textured, when either differs (T4b-B1-fix1,
// D-W8-505: the binding of a run, an atom of its own). True when it bound: one texture switch
// (D-W8-471); going from a textured piece to a silhouette of the same texture is not one.
[[nodiscard]] bool bind_run_texture(const render::gl_function_table &gl,
                                    std::int32_t textured_location, const batch_state &state,
                                    texture_cursor &cursor) noexcept {
    const bool switched = state.texture != cursor.bound;
    const int textured = textured_value_of(state);
    if (switched) {
        gl.glBindTexture(k_gl_texture_2d, state.texture);
        cursor.bound = state.texture;
    }
    if (switched || textured != cursor.textured) {
        gl.glUniform1i(textured_location, textured);
        cursor.textured = textured;
    }
    return switched;
}

// What draw_batch() carries from one run to the next for the stencil (R2D-SPRITE-SHADE H3b):
// whether a shadow came in this segment, and the pass GL is set for. Plain at the start:
// set_gl_state_for_drawing() turned the stencil test off and every color channel on, and the
// caller set u_stencil_discard to 0.
struct stencil_cursor {
    bool shadow_came = false;
    stencil_pass set_for = stencil_pass::plain;
    // False after a switch of program (N5a): u_stencil_discard is per program, so the value of
    // the program just bound is not known yet and the next pass sets it again.
    bool discard_known = true;
};

// Sets GL for `pass`, the stencil state and u_stencil_discard, when it is not the pass GL is
// already set for (or the discard of this program is not known yet).
void enter_stencil_pass(const render::gl_function_table &gl, stencil_pass pass,
                        std::int32_t discard_location, stencil_cursor &cursor) noexcept {
    if (pass == cursor.set_for && cursor.discard_known) {
        return;
    }
    if (pass != cursor.set_for) {
        set_stencil_pass(gl, pass);
    }
    gl.glUniform1i(discard_location, stencil_discard_of(pass));
    cursor.set_for = pass;
    cursor.discard_known = true;
}

// What draw_batch() carries from one run to the next for the scissor (R2D-CLIP-RECT C3a): whether
// the test is on, and the box GL holds. It starts as "off, box unknown" in every batch, because
// set_gl_state_for_drawing() turned the test off and never sets the box; an unknown box is never
// taken for a known one, so the first clipped run always sends its box.
struct scissor_cursor {
    bool enabled = false;
    bool box_known = false;
    clip_scissor box{};
};

// Scissors the run to the box of its clip index: index 0 (no clip) turns the test off, any other
// index sets the box when it is not the one GL holds, then turns the test on. Index 1, the empty
// clip, sends the zero box with the test on, so it draws nothing.
void apply_clip(const render::gl_function_table &gl, scissor_cursor &cursor, std::uint32_t index,
                const batch_uniforms &uniforms) noexcept {
    if (uniforms.clips == nullptr || index == 0) {
        if (cursor.enabled) {
            gl.glDisable(k_gl_scissor_test);
            cursor.enabled = false;
        }
        return;
    }
    const clip_scissor box = to_gl_scissor(uniforms.clips->box_of(index), uniforms.surface_height);
    if (!cursor.box_known || box.x != cursor.box.x || box.y != cursor.box.y ||
        box.w != cursor.box.w || box.h != cursor.box.h) {
        gl.glScissor(box.x, box.y, static_cast<GLsizei>(box.w), static_cast<GLsizei>(box.h));
        cursor.box = box;
        cursor.box_known = true;
    }
    if (!cursor.enabled) {
        gl.glEnable(k_gl_scissor_test);
        cursor.enabled = true;
    }
}

// Everything draw_batch() carries from one run to the next: the texture, the stencil, the scissor
// and the buffer GL is set for. One struct, so the helpers take it as one argument (GL-17).
struct run_state {
    texture_cursor texture;  // as if none: u_textured is 0 until a run binds its own
    stencil_cursor stencil;  // one batch is one segment: no shadow has come yet
    scissor_cursor scissor;  // off, box unknown: set_gl_state_for_drawing() left it so
    clip_chain_cursor chain; // nothing known at uniform point 0
    draw_buffer current = draw_buffer::common;
    bool shaped = false; // the program in use is a clip variant
};

// Draws `run` with the passes shadow_group.hpp gives it, one draw call per pass, and says how many
// were issued.
[[nodiscard]] std::uint64_t draw_run_passes(const render::gl_function_table &gl,
                                            const draw_run &run, std::int32_t discard_location,
                                            run_state &state) noexcept {
    stencil_cursor &cursor = state.stencil;
    const scissor_cursor &scissor = state.scissor;
    const run_passes passes = passes_of_run(run.state.stencil, cursor.shadow_came);
    if (passes.clear_stencil_first) {
        // The stencil clear obeys the scissor (glClear is clipped by it): the test is taken off
        // around the clear and on again before the first pass of this same run.
        if (scissor.enabled) {
            gl.glDisable(k_gl_scissor_test);
        }
        clear_stencil(gl);
        if (scissor.enabled) {
            gl.glEnable(k_gl_scissor_test);
        }
    }
    for (std::size_t pass = 0; pass < passes.count; ++pass) {
        enter_stencil_pass(gl, passes.passes[pass], discard_location, cursor);
        gl.glDrawElements(k_gl_triangles, static_cast<GLsizei>(run.index_count), k_gl_unsigned_int,
                          buffer_offset(run.first_index * sizeof(std::uint32_t)));
    }
    cursor.shadow_came = shadow_came_after(run.state.stencil, cursor.shadow_came);
    return passes.count;
}

} // namespace

namespace {

// The program of a run: by the buffer it reads, and whether its clip is a shape.
[[nodiscard]] run_program program_of(const batch_uniforms &uniforms, draw_buffer buffer,
                                     bool shaped) noexcept {
    const bool frame = buffer == draw_buffer::frame;
    if (shaped) {
        return frame ? uniforms.shapes.frame : uniforms.shapes.common;
    }
    if (frame) {
        return run_program{uniforms.frame_program, uniforms.frame_textured_location,
                           uniforms.frame_stencil_discard_location};
    }
    return run_program{uniforms.common_program, uniforms.textured_location,
                       uniforms.stencil_discard_location};
}

// What every step of one draw_batch() call reads and writes.
struct draw_context {
    // The references are bound here: a reference member has no default, so the constructor is
    // what gives cppcheck (uninitMemberVarNoCtor) the initialisation it asks for.
    draw_context(const render::gl_function_table &table, const batch_uniforms &uniform_values)
        : gl(table), uniforms(uniform_values) {}
    const render::gl_function_table &gl;
    const batch_uniforms &uniforms;
    // One batch is one segment, and every cursor starts as the batch found GL.
    run_state state{};
};

// A switch of buffer or of variant is a switch of program: the array of the buffer and the program
// are bound, and each program's uniforms are read anew. The common buffer with the common program
// is the state the stream was set up with, so a batch with no frame and no shape never leaves it.
void enter_program(draw_context &context, draw_buffer buffer, bool shaped) noexcept {
    run_state &state = context.state;
    if (buffer == state.current && shaped == state.shaped) {
        return;
    }
    context.gl.glBindVertexArray(buffer == draw_buffer::frame
                                     ? context.uniforms.frame_vertex_array
                                     : context.uniforms.common_vertex_array);
    context.gl.glUseProgram(program_of(context.uniforms, buffer, shaped).program);
    state.current = buffer;
    state.shaped = shaped;
    state.texture.textured = -1;
    state.stencil.discard_known = false;
}

// How a run is clipped: the index its scissor is taken from, and the offset of its chain when it
// has one to bind.
struct run_clip {
    std::uint32_t scissor_index = 0;
    std::uint32_t offset = k_chain_offset_unavailable;
};

// A chain that was not sent fails closed: index 1, the empty clip.
[[nodiscard]] run_clip clip_of_run(std::uint32_t index, const batch_uniforms &uniforms) noexcept {
    if (uniforms.clips == nullptr || uniforms.clips->chain_of(index).empty()) {
        return run_clip{index, k_chain_offset_unavailable};
    }
    const clip_chain_segment *chains = uniforms.shapes.chains;
    const std::uint32_t offset =
        chains != nullptr ? chains->offset_of(index) : k_chain_offset_unavailable;
    return run_clip{offset == k_chain_offset_unavailable ? 1U : index, offset};
}

// One run: its program, chain, texture and scissor, then its passes.
void draw_one_run(draw_context &context, const draw_run &run, batch_draw_counts &counts) noexcept {
    const render::gl_function_table &gl = context.gl;
    run_state &state = context.state;
    const run_clip clip = clip_of_run(run.state.clip, context.uniforms);
    const bool shaped = clip.offset != k_chain_offset_unavailable;
    enter_program(context, run.buffer, shaped);
    if (shaped) {
        (void)bind_clip_chain(gl, state.chain, context.uniforms.shapes.buffer, clip.offset);
    }
    const run_program program = program_of(context.uniforms, run.buffer, shaped);
    if (bind_run_texture(gl, program.textured_location, run.state, state.texture)) {
        ++counts.texture_switches;
    }
    apply_clip(gl, state.scissor, clip.scissor_index, context.uniforms);
    counts.calls += draw_run_passes(gl, run, program.stencil_discard_location, state);
}

} // namespace

gltfx_rslt<batch_draw_counts> draw_batch(const render::gl_function_table &gl,
                                         const triangle_batch &batch,
                                         const batch_uniforms &uniforms) noexcept {
    batch_draw_counts counts;
    draw_context context{gl, uniforms};
    const run_state &state = context.state;
    for (const draw_run &run : batch.runs()) {
        draw_one_run(context, run, counts);
    }
    if (state.scissor.enabled) {
        gl.glDisable(k_gl_scissor_test); // the batch leaves the test off, as it found it
    }
    // Leave GL as the common state (the common buffer, the common program).
    enter_program(context, draw_buffer::common, false);
    counts.shadow_segments = state.stencil.shadow_came ? 1U : 0U;
    if (counts.calls == 0) {
        return gltfx_rslt<batch_draw_counts>::ok(counts);
    }
    const gl_errors_of_operation errors = read_gl_errors(gl);
    if (errors.first != 0) {
        return gltfx_rslt<batch_draw_counts>::err(error_of_step(errors, k_reject_draw));
    }
    return gltfx_rslt<batch_draw_counts>::ok(counts);
}

} // namespace glintfx::draw2d
