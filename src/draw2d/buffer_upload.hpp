// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

#include "draw2d/prior_gl_errors.hpp"
#include "draw2d/vertex_stream.hpp"
#include "gl_functions.hpp"

// draw2d/buffer_upload.hpp - the one upload path of a GL buffer (internal, not frozen ABI). The
// vertex stream (vertex_stream.cpp) and the clip block payload (clip_chain_upload.cpp) both send
// their bytes through upload_one_buffer() below: moved here from vertex_stream.cpp, unchanged, so
// the two uploads cannot drift apart (R2D-CLIP-SHAPE F3 item 1).
namespace glintfx::draw2d {

// The values of the vendored registry (third_party/khronos/gl.xml).
inline constexpr render::GLenum k_gl_stream_draw = 0x88E0;
inline constexpr render::GLenum k_gl_out_of_memory = 0x0505;
inline constexpr render::GLbitfield k_gl_map_write_bit = 0x0002;
inline constexpr render::GLbitfield k_gl_map_invalidate_buffer_bit = 0x0008;

// One buffer of a stream and what goes into it (D-B7-1, Introduce Parameter Object): the GL target
// and name, the capacity the stream has RECORDED for it (updated here), and the bytes to send.
struct buffer_upload {
    render::GLenum target = 0;
    render::GLuint buffer = 0;
    // cppcheck-suppress uninitMemberVarNoCtor ; reason: a reference member has no default: every
    // buffer_upload is built by aggregate initialization, which binds it
    std::size_t &capacity;
    const void *data = nullptr;
    std::size_t bytes = 0;
};

// Sends the bytes to the buffer bound to its target, growing its storage (doubling, never
// shrinking) when they no longer fit. False when a mapping came back null or corrupted.
[[nodiscard]] inline bool send_to_buffer(const render::gl_function_table &gl,
                                         const buffer_upload &upload,
                                         vertex_upload_technique technique) noexcept {
    const render::GLenum target = upload.target;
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
        gl.glBufferData(target, static_cast<render::GLsizeiptr>(capacity), nullptr,
                        k_gl_stream_draw);
        gl.glBufferSubData(target, 0, static_cast<render::GLsizeiptr>(bytes), data);
        return true;
    }
    if (must_grow) {
        gl.glBufferData(target, static_cast<render::GLsizeiptr>(capacity), nullptr,
                        k_gl_stream_draw);
    }
    void *mapped = gl.glMapBufferRange(target, 0, static_cast<render::GLsizeiptr>(bytes),
                                       k_gl_map_write_bit | k_gl_map_invalidate_buffer_bit);
    if (mapped == nullptr) {
        return false;
    }
    std::memcpy(mapped, data, bytes);
    return gl.glUnmapBuffer(target) != 0;
}

// What the operation left in the queue: the first error, and whether any of them was out-of-memory.
struct gl_errors_of_operation {
    render::GLenum first = 0;
    bool out_of_memory = false;
};

[[nodiscard]] inline gl_errors_of_operation
read_gl_errors(const render::gl_function_table &gl) noexcept {
    gl_errors_of_operation result;
    for (int read = 0; read < k_max_gl_error_reads; ++read) {
        const render::GLenum error = gl.glGetError();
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
[[nodiscard]] inline gltfx_err error_of_step(const gl_errors_of_operation &errors,
                                             std::string_view token) noexcept {
    const render::GLenum code = errors.out_of_memory ? k_gl_out_of_memory : errors.first;
    gltfx_err error(errors.out_of_memory ? gltfx_err_code::out_of_memory
                                         : gltfx_err_code::platform_failure);
    error.with_rejected_value(token).with_os_error_code(static_cast<std::int64_t>(code));
    return error;
}

// A step that failed WITHOUT a GL error (a null or corrupted mapping, a glGen* that gave 0 with
// nothing in the queue): platform_failure with the token and no GL code.
[[nodiscard]] inline gltfx_err error_without_gl_code(std::string_view token) noexcept {
    return gltfx_err(gltfx_err_code::platform_failure).with_rejected_value(token);
}

// Sends one buffer, reads ITS errors BEFORE the next buffer is touched (so each carries its own
// token), and on any failure forgets the capacity: send_to_buffer() recorded the grown capacity
// BEFORE glBufferData had answered, and after a failure the buffer may not have it (an
// out-of-memory growth keeps the OLD store), so a later batch that "fits" the recorded capacity
// would map past the real store and fail for ever. Forgetting it makes the next upload specify the
// store again.
[[nodiscard]] inline gltfx_rslt<void> upload_one_buffer(const render::gl_function_table &gl,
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

} // namespace glintfx::draw2d
