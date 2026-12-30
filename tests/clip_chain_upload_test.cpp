// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/sink.hpp>

#include "draw2d/clip_chain_upload.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_chain_upload_test.cpp - R2D-CLIP-SHAPE, F3 item (1): one upload of the segment payload to
// the uniform buffer per segment, through the SAME send_to_buffer() the vertex stream uses (no
// second upload path). The expected calls are written from the GL rule of the orphan technique
// (glBindBuffer, glBufferData of the capacity, glBufferSubData of the bytes, then the error read),
// never from the code. Fake GL functions record every call, in order.

namespace {

using glintfx::gltfx_log_event;
using glintfx::gltfx_log_set_sink;
using glintfx::gltfx_log_severity;
using glintfx::gltfx_log_sink;
using glintfx::draw2d::clip_upload_target;
using glintfx::draw2d::upload_clip_payload;
using glintfx::draw2d::vertex_upload_technique;
using glintfx::render::gl_function_table;
using glintfx::render::GLbitfield;
using glintfx::render::GLboolean;
using glintfx::render::GLenum;
using glintfx::render::GLintptr;
using glintfx::render::GLsizeiptr;
using glintfx::render::GLuint;

constexpr GLenum k_gl_uniform_buffer = 0x8A11; // GL_UNIFORM_BUFFER
constexpr GLenum k_gl_stream_draw = 0x88E0;    // GL_STREAM_DRAW
constexpr GLenum k_gl_out_of_memory = 0x0505;  // GL_OUT_OF_MEMORY
constexpr GLuint k_buffer = 41;
constexpr std::size_t k_block_bytes = 4112; // sizeof(clip_block): the header plus 64 shapes
constexpr std::size_t k_payload_bytes = k_block_bytes + 256;

enum class op : std::uint8_t { bind, data, sub_data, map, unmap, get_error };

struct record {
    op kind = op::bind;
    GLenum target = 0;
    GLsizeiptr size = 0;
    GLintptr offset = 0;
    GLuint usage = 0;
    std::vector<std::byte> bytes; // what the sub-data or the mapping received
};

std::vector<record> log;
std::vector<GLenum> error_queue; // the errors glGetError returns, one per call, first first
std::vector<std::byte> mapped_store;

void GLINTFX_GL_APIENTRY fake_bind_buffer(GLenum target, GLuint buffer) {
    (void)buffer;
    log.push_back(record{op::bind, target, 0, 0, 0, {}});
}

void GLINTFX_GL_APIENTRY fake_buffer_data(GLenum target, GLsizeiptr size, const void *data,
                                          GLenum usage) {
    (void)data;
    log.push_back(record{op::data, target, size, 0, usage, {}});
}

void GLINTFX_GL_APIENTRY fake_buffer_sub_data(GLenum target, GLintptr offset, GLsizeiptr size,
                                              const void *data) {
    const auto *first = static_cast<const std::byte *>(data);
    log.push_back(
        record{op::sub_data, target, size, offset, 0, std::vector<std::byte>(first, first + size)});
}

GLenum GLINTFX_GL_APIENTRY fake_get_error() {
    log.push_back(record{op::get_error, 0, 0, 0, 0, {}});
    if (error_queue.empty()) {
        return 0;
    }
    const GLenum error = error_queue.front();
    error_queue.erase(error_queue.begin());
    return error;
}

void *GLINTFX_GL_APIENTRY fake_map_range(GLenum target, GLintptr offset, GLsizeiptr length,
                                         GLbitfield access) {
    (void)access;
    log.push_back(record{op::map, target, length, offset, 0, {}});
    mapped_store.assign(static_cast<std::size_t>(length), std::byte{0});
    return mapped_store.data();
}

GLboolean GLINTFX_GL_APIENTRY fake_unmap(GLenum target) {
    log.push_back(record{op::unmap, target, 0, 0, 0, {}});
    return 1;
}

gl_function_table fake_table() {
    gl_function_table table;
    table.glBindBuffer = &fake_bind_buffer;
    table.glBufferData = &fake_buffer_data;
    table.glBufferSubData = &fake_buffer_sub_data;
    table.glGetError = &fake_get_error;
    table.glMapBufferRange = &fake_map_range;
    table.glUnmapBuffer = &fake_unmap;
    return table;
}

std::vector<std::byte> payload_of(std::size_t bytes, std::uint8_t seed) {
    std::vector<std::byte> out(bytes);
    for (std::size_t i = 0; i < bytes; ++i) {
        out[i] = static_cast<std::byte>((seed + i) & 0xFFU);
    }
    return out;
}

// --- One segment, one upload: the first payload grows the store to its own size, the bytes go in
// with glBufferSubData, and the error queue is read once after them. ---

void one_segment_is_one_upload() {
    log.clear();
    gl_function_table gl = fake_table();
    clip_upload_target target{k_buffer, 0};
    const auto payload = payload_of(k_payload_bytes, 7);
    GLINTFX_CHECK(
        !upload_clip_payload(gl, target, vertex_upload_technique::orphan_and_sub_data, payload)
             .has_error());
    // [0] the drain's read of the queue (empty), then the upload itself, then its error read
    GLINTFX_CHECK(log.size() == 5);
    GLINTFX_CHECK(log[0].kind == op::get_error);
    GLINTFX_CHECK(log[1].kind == op::bind && log[1].target == k_gl_uniform_buffer);
    GLINTFX_CHECK(log[2].kind == op::data && log[2].target == k_gl_uniform_buffer);
    GLINTFX_CHECK(log[2].size == static_cast<GLsizeiptr>(k_payload_bytes));
    GLINTFX_CHECK(log[2].usage == k_gl_stream_draw);
    GLINTFX_CHECK(log[3].kind == op::sub_data && log[3].offset == 0);
    GLINTFX_CHECK(log[3].bytes == payload);
    GLINTFX_CHECK(log[4].kind == op::get_error);
    GLINTFX_CHECK(target.capacity == k_payload_bytes);
}

// --- A smaller second segment keeps the grown store: still one upload, with the capacity sent
// again, because the orphan technique specifies the store on every upload. ---

void smaller_segment_keeps_the_capacity() {
    log.clear();
    gl_function_table gl = fake_table();
    clip_upload_target target{k_buffer, k_payload_bytes};
    const auto payload = payload_of(256, 3);
    GLINTFX_CHECK(
        !upload_clip_payload(gl, target, vertex_upload_technique::orphan_and_sub_data, payload)
             .has_error());
    GLINTFX_CHECK(log.size() ==
                  5); // the drain's read, then the upload (bind, data, sub, error read)
    GLINTFX_CHECK(log[2].size == static_cast<GLsizeiptr>(k_payload_bytes));
    GLINTFX_CHECK(log[3].size == 256);
    GLINTFX_CHECK(target.capacity == k_payload_bytes);
}

// --- An empty payload (no shaped chain in the segment) sends nothing at all. ---

void empty_payload_sends_nothing() {
    log.clear();
    gl_function_table gl = fake_table();
    clip_upload_target target{k_buffer, 0};
    GLINTFX_CHECK(!upload_clip_payload(gl, target, vertex_upload_technique::orphan_and_sub_data,
                                       std::span<const std::byte>{})
                       .has_error());
    GLINTFX_CHECK(log.empty());
    GLINTFX_CHECK(target.capacity == 0);
}

// --- A GL out-of-memory after the upload is an error, and the recorded capacity is forgotten, so
// the next segment specifies the store again (the rule of upload_one_buffer). ---

void failed_upload_forgets_the_capacity() {
    log.clear();
    gl_function_table gl = fake_table();
    clip_upload_target target{k_buffer, 0};
    error_queue = {0,
                   k_gl_out_of_memory}; // the drain reads the 0 and stops; the upload reads the OOM
    const auto payload = payload_of(k_payload_bytes, 9);
    GLINTFX_CHECK(
        upload_clip_payload(gl, target, vertex_upload_technique::orphan_and_sub_data, payload)
            .has_error());
    GLINTFX_CHECK(target.capacity == 0);
}

// --- The mapping technique goes through the same function: grow, map, copy, unmap. ---

void map_technique_uses_the_same_path() {
    log.clear();
    gl_function_table gl = fake_table();
    clip_upload_target target{k_buffer, k_payload_bytes};
    const auto payload = payload_of(128, 5);
    GLINTFX_CHECK(
        !upload_clip_payload(gl, target, vertex_upload_technique::map_range_invalidate, payload)
             .has_error());
    GLINTFX_CHECK(log.size() == 5);
    GLINTFX_CHECK(log[2].kind == op::map && log[2].size == 128);
    GLINTFX_CHECK(log[3].kind == op::unmap);
    GLINTFX_CHECK(mapped_store == payload);
}

// --- (d) The consumer's errors pending before the upload are drained, said once each, and not
// blamed on the upload: the drain runs after the empty-payload return, so a frame with no shape
// makes no GL call at all (the queue is left as it was). ---

struct captured_event {
    std::string name;
    GLenum gl_error = 0;
};
std::vector<captured_event> captured;

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void capture_sink(void *, const gltfx_log_event &event) noexcept {
    captured_event entry;
    entry.name = std::string(event.name());
    if (!event.fields().empty()) {
        entry.gl_error = static_cast<GLenum>(event.fields()[0].value.unsigned_integer());
    }
    captured.push_back(entry);
}

void drains_prior_errors_before_the_upload() {
    log.clear();
    captured.clear();
    gltfx_log_set_sink(gltfx_log_sink{&capture_sink, nullptr, gltfx_log_severity::trace});
    gl_function_table gl = fake_table();
    clip_upload_target target{k_buffer, 0};
    error_queue = {0x0502}; // GL_INVALID_OPERATION, left by someone else
    const auto payload = payload_of(256, 4);
    GLINTFX_CHECK(
        !upload_clip_payload(gl, target, vertex_upload_technique::orphan_and_sub_data, payload)
             .has_error());
    // the drain reads the error (and says it), reads the empty queue, then the upload follows
    GLINTFX_CHECK(log.size() == 6);
    GLINTFX_CHECK(log[0].kind == op::get_error && log[1].kind == op::get_error);
    GLINTFX_CHECK(log[2].kind == op::bind && log[2].target == k_gl_uniform_buffer);
    GLINTFX_CHECK(captured.size() == 1);
    if (captured.size() == 1) {
        GLINTFX_CHECK(captured[0].name == "draw2d_prior_gl_error");
        GLINTFX_CHECK(captured[0].gl_error == 0x0502);
    }
    gltfx_log_set_sink(gltfx_log_sink{});
}

void empty_payload_makes_no_gl_call_and_does_not_drain() {
    log.clear();
    captured.clear();
    gl_function_table gl = fake_table();
    clip_upload_target target{k_buffer, 0};
    error_queue = {0x0502};
    GLINTFX_CHECK(!upload_clip_payload(gl, target, vertex_upload_technique::orphan_and_sub_data,
                                       std::span<const std::byte>{})
                       .has_error());
    GLINTFX_CHECK(log.empty());
    GLINTFX_CHECK(error_queue.size() == 1); // nothing was read
    GLINTFX_CHECK(captured.empty());
    error_queue.clear();
}

} // namespace

GLINTFX_TEST(clip_chain_upload_drains_prior_errors_first) {
    drains_prior_errors_before_the_upload();
}
GLINTFX_TEST(clip_chain_upload_empty_payload_no_drain) {
    empty_payload_makes_no_gl_call_and_does_not_drain();
}
GLINTFX_TEST(clip_chain_upload_one_segment_is_one_upload) { one_segment_is_one_upload(); }
GLINTFX_TEST(clip_chain_upload_smaller_segment_keeps_capacity) {
    smaller_segment_keeps_the_capacity();
}
GLINTFX_TEST(clip_chain_upload_empty_payload_sends_nothing) { empty_payload_sends_nothing(); }
GLINTFX_TEST(clip_chain_upload_failure_forgets_capacity) { failed_upload_forgets_the_capacity(); }
GLINTFX_TEST(clip_chain_upload_map_technique_same_path) { map_technique_uses_the_same_path(); }
