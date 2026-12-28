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
constexpr GLenum k_gl_stream_draw = 0x88E0;
constexpr GLenum k_gl_float = 0x1406;
constexpr GLenum k_gl_unsigned_int = 0x1405;
constexpr GLenum k_gl_triangles = 0x0004;
constexpr GLenum k_gl_texture_2d = 0x0DE1;
constexpr GLenum k_gl_scissor_test = 0x0C11;
constexpr GLenum k_gl_out_of_memory = 0x0505;
constexpr GLbitfield k_gl_map_write_bit = 0x0002;
constexpr GLbitfield k_gl_map_invalidate_buffer_bit = 0x0008;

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

// One buffer of the stream and what goes into it (D-B7-1, Introduce Parameter Object): the GL
// target and name, the capacity the stream has RECORDED for it (updated here), and the bytes to
// send.
struct buffer_upload {
    GLenum target = 0;
    GLuint buffer = 0;
    // cppcheck-suppress uninitMemberVarNoCtor ; reason: a reference member has no default: every
    // buffer_upload is built by aggregate initialization, which binds it
    std::size_t &capacity;
    const void *data = nullptr;
    std::size_t bytes = 0;
};

// Sends the bytes to the buffer bound to its target, growing its storage (doubling, never
// shrinking) when they no longer fit. False when a mapping came back null or corrupted.
[[nodiscard]] bool send_to_buffer(const render::gl_function_table &gl, const buffer_upload &upload,
                                  vertex_upload_technique technique) noexcept {
    const GLenum target = upload.target;
    const void *data = upload.data;
    const std::size_t bytes = upload.bytes;
    std::size_t &capacity = upload.capacity;
    gl.glBindBuffer(target, upload.buffer);
    const bool must_grow = bytes > capacity;
    if (must_grow) {
        capacity = std::max(bytes, capacity * 2);
    }
    if (technique == vertex_upload_technique::orphan_and_sub_data) {
        // Orphaning on EVERY upload is the technique: the driver hands out fresh storage instead of
        // waiting for the card to finish with the old one.
        gl.glBufferData(target, static_cast<GLsizeiptr>(capacity), nullptr, k_gl_stream_draw);
        gl.glBufferSubData(target, 0, static_cast<GLsizeiptr>(bytes), data);
        return true;
    }
    if (must_grow) {
        gl.glBufferData(target, static_cast<GLsizeiptr>(capacity), nullptr, k_gl_stream_draw);
    }
    void *mapped = gl.glMapBufferRange(target, 0, static_cast<GLsizeiptr>(bytes),
                                       k_gl_map_write_bit | k_gl_map_invalidate_buffer_bit);
    if (mapped == nullptr) {
        return false;
    }
    std::memcpy(mapped, data, bytes);
    return gl.glUnmapBuffer(target) != 0;
}

// What the operation left in the queue: the first error, and whether any of them was out-of-memory.
struct gl_errors_of_operation {
    GLenum first = 0;
    bool out_of_memory = false;
};

[[nodiscard]] gl_errors_of_operation read_gl_errors(const render::gl_function_table &gl) noexcept {
    gl_errors_of_operation result;
    for (int read = 0; read < k_max_gl_error_reads; ++read) {
        const GLenum error = gl.glGetError();
        if (error == 0) {
            break;
        }
        if (result.first == 0) {
            result.first = error;
        }
        result.out_of_memory = result.out_of_memory || error == k_gl_out_of_memory;
    }
    return result;
}

// The error of a step whose GL queue held `errors`: GL_OUT_OF_MEMORY is out_of_memory, anything
// else is platform_failure; the token names the step and the GL code rides in os_error_code.
[[nodiscard]] gltfx_err error_of_step(const gl_errors_of_operation &errors,
                                      std::string_view token) noexcept {
    const GLenum code = errors.out_of_memory ? k_gl_out_of_memory : errors.first;
    gltfx_err error(errors.out_of_memory ? gltfx_err_code::out_of_memory
                                         : gltfx_err_code::platform_failure);
    error.with_rejected_value(token).with_os_error_code(static_cast<std::int64_t>(code));
    return error;
}

// A step that failed WITHOUT a GL error (a null or corrupted mapping, a glGen* that gave 0 with
// nothing in the queue): platform_failure with the token and no GL code.
[[nodiscard]] gltfx_err error_without_gl_code(std::string_view token) noexcept {
    return gltfx_err(gltfx_err_code::platform_failure).with_rejected_value(token);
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

namespace {

// Sends one buffer, reads ITS errors BEFORE the next buffer is touched (so each carries its own
// token), and on any failure forgets the capacity: send_to_buffer() recorded the grown capacity
// BEFORE glBufferData had answered, and after a failure the buffer may not have it (an
// out-of-memory growth keeps the OLD store), so a later batch that "fits" the recorded capacity
// would map past the real store and fail for ever. Forgetting it makes the next upload specify the
// store again.
[[nodiscard]] gltfx_rslt<void> upload_one_buffer(const render::gl_function_table &gl,
                                                 const buffer_upload &upload,
                                                 vertex_upload_technique technique,
                                                 std::string_view token) noexcept {
    const bool sent = send_to_buffer(gl, upload, technique);
    const gl_errors_of_operation errors = read_gl_errors(gl);
    if (errors.first != 0 || !sent) {
        upload.capacity = 0;
    }
    if (errors.first != 0) {
        return gltfx_rslt<void>::err(error_of_step(errors, token));
    }
    if (!sent) {
        return gltfx_rslt<void>::err(error_without_gl_code(token));
    }
    return gltfx_rslt<void>::ok();
}

} // namespace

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
    texture_cursor texture; // as if none: u_textured is 0 until a run binds its own
    stencil_cursor stencil; // one batch is one segment: no shadow has come yet
    scissor_cursor scissor; // off, box unknown: set_gl_state_for_drawing() left it so
    draw_buffer current = draw_buffer::common;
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

// Binds the array and the program of the buffer a run reads (N5a). The common buffer is the state
// the stream was set up with, so it is the one a batch with no frame starts from and never leaves.
void bind_buffer_objects(const render::gl_function_table &gl, draw_buffer buffer,
                         const batch_uniforms &uniforms) noexcept {
    if (buffer == draw_buffer::frame) {
        gl.glBindVertexArray(uniforms.frame_vertex_array);
        gl.glUseProgram(uniforms.frame_program);
        return;
    }
    gl.glBindVertexArray(uniforms.common_vertex_array);
    gl.glUseProgram(uniforms.common_program);
}

} // namespace

namespace {

// A switch of buffer is a switch of program: the array and the program of the new buffer are bound,
// and each program's uniforms are read anew.
void enter_buffer(const render::gl_function_table &gl, draw_buffer buffer,
                  const batch_uniforms &uniforms, run_state &state) noexcept {
    if (buffer == state.current) {
        return;
    }
    bind_buffer_objects(gl, buffer, uniforms);
    state.current = buffer;
    state.texture.textured = -1;
    state.stencil.discard_known = false;
}

} // namespace

gltfx_rslt<batch_draw_counts> draw_batch(const render::gl_function_table &gl,
                                         const triangle_batch &batch,
                                         const batch_uniforms &uniforms) noexcept {
    batch_draw_counts counts;
    run_state state; // one batch is one segment, and every cursor starts as the batch found GL
    for (const draw_run &run : batch.runs()) {
        enter_buffer(gl, run.buffer, uniforms, state);
        const bool frame = run.buffer == draw_buffer::frame;
        const std::int32_t textured_location =
            frame ? uniforms.frame_textured_location : uniforms.textured_location;
        if (bind_run_texture(gl, textured_location, run.state, state.texture)) {
            ++counts.texture_switches;
        }
        apply_clip(gl, state.scissor, run.state.clip, uniforms);
        const std::int32_t discard_location =
            frame ? uniforms.frame_stencil_discard_location : uniforms.stencil_discard_location;
        counts.calls += draw_run_passes(gl, run, discard_location, state);
    }
    if (state.scissor.enabled) {
        gl.glDisable(k_gl_scissor_test); // the batch leaves the test off, as it found it
    }
    if (state.current != draw_buffer::common) {
        bind_buffer_objects(gl, draw_buffer::common, uniforms); // leave GL as the common state
    }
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
