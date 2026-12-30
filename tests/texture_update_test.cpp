// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <iterator>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/color.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/severity.hpp>
#include <glintfx/core/log/sink.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>

#include "draw2d/mipmap_reduce.hpp"
#include "draw2d/texture_update.hpp"
#include "draw2d/texture_upload.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// texture_update_test.cpp - R2D-TEXTURE, fatia T3: the writing of an accepted update_texture()
// (draw2d/texture_update.hpp) into the GL texture object, against a FAKE context and a table of
// FAKE GL functions that keep what the code asked of the card: the order against the context, the
// unpack state at each glTexSubImage2D, every glTexSubImage2D with its rectangle and its bytes, the
// binding left behind. The textures are made by the making (texture_upload.hpp, proved by
// texture_upload_test) over the same fake card.
//
// THE ORACLE OF THE REDUCED LEVELS IS NOT THIS CODE: a texture made from the image, then updated,
// must keep the very texels of a texture MADE from the whole new image (the image with the
// rectangle pasted in), which the making computes level by level (mipmap_reduce_test). The touched
// rectangles of each level are the brute-force values of contas_t3b.py (ordem T3, Anexo C), and the
// stored bytes the literals of texture_upload_test (255, 0, 0, 128 is stored as 188, 0, 0, 128).
//
// T3-FIX1 (the N1 review of T3): a rectangle taller than wide (the touched rectangles of
// contas_t3fix1.py, ordem T3-fix1, Anexo C); a writing the card refuses gives the kept texels back,
// and the refused texels never reach the card through a later update (the reviewer's scenario);
// and the converted texels are freed on every path, counted here by a counting allocator.
//
// A DECLARED DOWNGRADE (GODS_LAWS.md GL-09): no window, no driver; the call on a real context is
// the cell TU of draw2d_parity_test.

using glintfx::gltfx_err_code;
using glintfx::gltfx_image_view;
using glintfx::gltfx_pixel_format;
using glintfx::gltfx_rgba8;
using glintfx::gltfx_rslt;
using glintfx::gltfx_texture_2d_desc;
using glintfx::texture_2d_impl;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::create_texture_object;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::texel_rect;
using glintfx::draw2d::texture_gl_access;
using glintfx::draw2d::update_texture_object;
using glintfx::render::gl_function_table;
using glintfx::render::GLenum;
using glintfx::render::GLint;
using glintfx::render::GLsizei;
using glintfx::render::GLuint;

namespace {

// gl.xml
constexpr GLenum k_texture_2d = 0x0DE1;
constexpr GLenum k_rgba = 0x1908;
constexpr GLenum k_unsigned_byte = 0x1401;
constexpr GLenum k_unpack_alignment = 0x0CF5;
constexpr GLenum k_unpack_row_length = 0x0CF2;
constexpr GLenum k_unpack_skip_rows = 0x0CF3;
constexpr GLenum k_unpack_skip_pixels = 0x0CF4;
constexpr GLenum k_pixel_unpack_buffer = 0x88EC;
constexpr GLenum k_max_texture_size = 0x0D33;
constexpr GLenum k_texture0 = 0x84C0;
constexpr GLenum k_out_of_memory = 0x0505;
constexpr GLenum k_invalid_enum = 0x0500;
constexpr GLenum k_invalid_operation = 0x0502;

// One glTexSubImage2D as the card received it, with the state around it at that moment.
// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
struct sub_upload {
    GLint level = -1;
    GLint x = -1;
    GLint y = -1;
    GLsizei width = 0;
    GLsizei height = 0;
    GLenum format = 0;
    GLenum type = 0;
    std::vector<unsigned char> bytes; // the rectangle, read as GL reads it with the unpack state
    std::map<GLenum, GLint> unpack;
    GLuint unpack_buffer = 0;
    GLuint bound_texture = 0;
    GLenum active_unit = 0;
};

struct fake_card {
    int gl_calls = 0;
    std::vector<GLenum> error_queue;
    GLenum error_after_sub_upload = 0;
    GLuint next_name = 40;
    std::map<GLenum, GLint> unpack;
    GLuint unpack_buffer = 0;
    GLuint bound_texture = 0;
    GLenum active_unit = 0;
    std::vector<sub_upload> sub_uploads;
    std::vector<unsigned char> uploaded; // the bytes of every glTexImage2D, level after level
    std::vector<GLuint> uploaded_to;     // the texture bound at every glTexImage2D, in order
};
fake_card card;

struct fake_context {
    bool fail = false;
    int current_calls = 0;
    int gl_calls_at_last_current = -1;
};
fake_context context;

int owner_token = 0;

// State a careless consumer could have left behind: every one of these must be overwritten.
void plant_hostile_state() {
    card.unpack = {{k_unpack_alignment, 8},
                   {k_unpack_row_length, 3},
                   {k_unpack_skip_rows, 2},
                   {k_unpack_skip_pixels, 1}};
    card.unpack_buffer = 77;
    card.active_unit = k_texture0 + 3;
}

void reset() {
    card = fake_card{};
    context = fake_context{};
}

gltfx_rslt<void> fake_make_current(void *) noexcept {
    ++context.current_calls;
    context.gl_calls_at_last_current = card.gl_calls;
    if (context.fail) {
        return gltfx_rslt<void>::err(
            glintfx::gltfx_err(gltfx_err_code::platform_failure).with_rejected_value("context"));
    }
    return gltfx_rslt<void>::ok();
}

GLenum GLINTFX_GL_APIENTRY f_get_error() {
    ++card.gl_calls;
    if (card.error_queue.empty()) {
        return 0;
    }
    const GLenum first = card.error_queue.front();
    card.error_queue.erase(card.error_queue.begin());
    return first;
}
void GLINTFX_GL_APIENTRY f_get_integer(GLenum pname, GLint *data) {
    ++card.gl_calls;
    *data = pname == k_max_texture_size ? 4096 : 0;
}
void GLINTFX_GL_APIENTRY f_bind_buffer(GLenum target, GLuint name) {
    ++card.gl_calls;
    if (target == k_pixel_unpack_buffer) {
        card.unpack_buffer = name;
    }
}
void GLINTFX_GL_APIENTRY f_pixel_store(GLenum pname, GLint value) {
    ++card.gl_calls;
    card.unpack[pname] = value;
}
void GLINTFX_GL_APIENTRY f_active_texture(GLenum unit) {
    ++card.gl_calls;
    card.active_unit = unit;
}
void GLINTFX_GL_APIENTRY f_gen_textures(GLsizei n, GLuint *names) {
    ++card.gl_calls;
    for (GLsizei i = 0; i < n; ++i) {
        names[i] = card.next_name++;
    }
}
void GLINTFX_GL_APIENTRY f_delete_textures(GLsizei, const GLuint *) { ++card.gl_calls; }
void GLINTFX_GL_APIENTRY f_bind_texture(GLenum target, GLuint name) {
    ++card.gl_calls;
    if (target == k_texture_2d) {
        card.bound_texture = name;
    }
}
void GLINTFX_GL_APIENTRY f_tex_parameter(GLenum, GLenum, GLint) { ++card.gl_calls; }
// The creation writes each level as tightly packed rows (alignment 1, row length 0, no skips): the
// bytes are width x height x 4, in a row.
void GLINTFX_GL_APIENTRY f_tex_image(GLenum, GLint, GLint, GLsizei width, GLsizei height, GLint,
                                     GLenum, GLenum, const void *pixels) {
    ++card.gl_calls;
    card.uploaded_to.push_back(card.bound_texture);
    if (pixels != nullptr) {
        const auto *first = static_cast<const unsigned char *>(pixels);
        card.uploaded.insert(card.uploaded.end(), first,
                             first + static_cast<std::size_t>(width) * height * 4);
    }
}

// The rectangle as GL reads it from client memory: rows of GL_UNPACK_ROW_LENGTH texels (the width
// when it is 0), starting GL_UNPACK_SKIP_ROWS rows and GL_UNPACK_SKIP_PIXELS texels in (alignment
// 1, four bytes a texel; the code sets alignment 1, and the case checks it).
[[nodiscard]] std::vector<unsigned char> rectangle_read(const void *pixels, GLsizei width,
                                                        GLsizei height) {
    const auto row_length = static_cast<std::size_t>(
        card.unpack[k_unpack_row_length] == 0 ? width : card.unpack[k_unpack_row_length]);
    const auto skip_rows = static_cast<std::size_t>(card.unpack[k_unpack_skip_rows]);
    const auto skip_pixels = static_cast<std::size_t>(card.unpack[k_unpack_skip_pixels]);
    const auto *first = static_cast<const unsigned char *>(pixels);
    std::vector<unsigned char> bytes;
    for (std::size_t row = 0; row < static_cast<std::size_t>(height); ++row) {
        const unsigned char *start = first + ((skip_rows + row) * row_length + skip_pixels) * 4;
        bytes.insert(bytes.end(), start, start + static_cast<std::size_t>(width) * 4);
    }
    return bytes;
}

void GLINTFX_GL_APIENTRY f_tex_sub_image(GLenum target, GLint level, GLint x, GLint y,
                                         GLsizei width, GLsizei height, GLenum format, GLenum type,
                                         const void *pixels) {
    ++card.gl_calls;
    if (target != k_texture_2d) {
        return;
    }
    sub_upload sent{level,
                    x,
                    y,
                    width,
                    height,
                    format,
                    type,
                    {},
                    card.unpack,
                    card.unpack_buffer,
                    card.bound_texture,
                    card.active_unit};
    if (pixels != nullptr && width > 0 && height > 0) {
        sent.bytes = rectangle_read(pixels, width, height);
    }
    card.sub_uploads.push_back(sent);
    if (card.error_after_sub_upload != 0) {
        card.error_queue.push_back(card.error_after_sub_upload);
    }
}

[[nodiscard]] gl_function_table fake_table() {
    gl_function_table t;
    t.glGetError = &f_get_error;
    t.glGetIntegerv = &f_get_integer;
    t.glBindBuffer = &f_bind_buffer;
    t.glPixelStorei = &f_pixel_store;
    t.glActiveTexture = &f_active_texture;
    t.glGenTextures = &f_gen_textures;
    t.glDeleteTextures = &f_delete_textures;
    t.glBindTexture = &f_bind_texture;
    t.glTexParameteri = &f_tex_parameter;
    t.glTexImage2D = &f_tex_image;
    t.glTexSubImage2D = &f_tex_sub_image;
    return t;
}
const gl_function_table k_table = fake_table();

[[nodiscard]] texture_gl_access access() {
    return texture_gl_access{&context, &fake_make_current, &k_table, &owner_token};
}

// An image the case owns: `texels` row by row, straight sRGB.
struct owned_image {
    std::vector<std::byte> bytes;
    std::uint32_t width = 0U;
    std::uint32_t height = 0U;
};

[[nodiscard]] owned_image image_of(const std::vector<gltfx_rgba8> &texels, std::uint32_t width,
                                   std::uint32_t height) {
    std::vector<std::byte> bytes;
    for (const gltfx_rgba8 texel : texels) {
        bytes.push_back(std::byte{texel.red});
        bytes.push_back(std::byte{texel.green});
        bytes.push_back(std::byte{texel.blue});
        bytes.push_back(std::byte{texel.alpha});
    }
    // A prvalue, never a named local (INBOX MSVC-ASAN-PADDING-RETURN, T2a-win).
    return owned_image{std::move(bytes), width, height};
}

[[nodiscard]] gltfx_image_view view_of(const owned_image &image) {
    return gltfx_image_view{.pixels = std::span<const std::byte>(image.bytes),
                            .width = image.width,
                            .height = image.height,
                            .bytes_per_row = static_cast<std::size_t>(image.width) * 4,
                            .pixel_format = gltfx_pixel_format::rgba8_srgb_straight};
}

// `width` x `height` texels, each a different colour (alpha too), so a texel from the wrong place
// shows.
[[nodiscard]] std::vector<gltfx_rgba8> varied(std::uint32_t width, std::uint32_t height,
                                              std::uint32_t seed) {
    std::vector<gltfx_rgba8> texels;
    for (std::uint32_t i = 0; i < width * height; ++i) {
        const std::uint32_t v = (i + seed) * 2654435761U;
        texels.push_back(gltfx_rgba8{
            static_cast<std::uint8_t>(v >> 24U), static_cast<std::uint8_t>(v >> 16U),
            static_cast<std::uint8_t>(v >> 8U), static_cast<std::uint8_t>(64U + (v % 192U))});
    }
    return texels;
}

// `base` with the `width` x `height` texels of `patch` pasted at (x, y).
[[nodiscard]] std::vector<gltfx_rgba8> pasted(std::vector<gltfx_rgba8> base,
                                              std::uint32_t base_width,
                                              const std::vector<gltfx_rgba8> &patch,
                                              const texel_rect &at) {
    const std::uint32_t width = at.columns.last - at.columns.first + 1U;
    for (std::uint32_t row = at.rows.first; row <= at.rows.last; ++row) {
        for (std::uint32_t column = at.columns.first; column <= at.columns.last; ++column) {
            base[row * base_width + column] =
                patch[(row - at.rows.first) * width + (column - at.columns.first)];
        }
    }
    return base;
}

// A prvalue, never a named local (INBOX MSVC-ASAN-PADDING-RETURN, T2a-win).
[[nodiscard]] gltfx_texture_2d_desc levels(std::uint32_t count, bool updatable) {
    return gltfx_texture_2d_desc{.mipmap_levels = count, .updatable = updatable};
}

// Made updatable unless the case says otherwise.
[[nodiscard]] texture_2d_impl *made(const owned_image &image, std::uint32_t reduced_levels,
                                    bool updatable = true) {
    const gltfx_rslt<texture_2d_impl *> result = create_texture_object(
        access(), view_of(image), levels(reduced_levels, updatable), default_batch_allocator());
    GLINTFX_CHECK(result.has_value());
    return result.has_value() ? result.value() : nullptr;
}

[[nodiscard]] bool same_texels(std::span<const gltfx_rgba8> a, std::span<const gltfx_rgba8> b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].red != b[i].red || a[i].green != b[i].green || a[i].blue != b[i].blue ||
            a[i].alpha != b[i].alpha) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool refused_as(const gltfx_rslt<void> &result, gltfx_err_code code,
                              std::string_view field, std::int64_t os_code) {
    return result.has_error() && result.err().code() == code &&
           result.err().rejected_value() == field && result.err().os_error_code() == os_code;
}

[[nodiscard]] bool same_rect(const sub_upload &sent, GLint level, GLint x, GLint y, GLsizei width,
                             GLsizei height) {
    return sent.level == level && sent.x == x && sent.y == y && sent.width == width &&
           sent.height == height;
}

void *refuse_everything(void *, std::size_t) noexcept { return nullptr; }

constexpr texel_rect k_two_by_one_at_1_2{{1U, 2U}, {2U, 2U}};

// The log of the case: the name, category, severity and first field of every event, copied out
// during the call (an event is valid only inside it). W8 deep verification I-2 (D-W8-2018).
struct logged_event {
    std::string name;
    std::string category;
    glintfx::gltfx_log_severity severity = glintfx::gltfx_log_severity::unknown;
    std::string field;
    std::uint64_t value = 0;
};
std::vector<logged_event> logged;

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void log_sink(void *, const glintfx::gltfx_log_event &event) noexcept {
    logged_event entry;
    entry.name = std::string(event.name());
    entry.category = std::string(event.category());
    entry.severity = event.severity();
    if (!event.fields().empty()) {
        entry.field = std::string(event.fields()[0].name);
        entry.value = event.fields()[0].value.unsigned_integer();
    }
    logged.push_back(entry);
}

// The prior-error events of the case, in order; every other event is left out.
[[nodiscard]] std::vector<logged_event> prior_errors_logged() {
    std::vector<logged_event> prior;
    for (const logged_event &entry : logged) {
        if (entry.name == "draw2d_prior_gl_error") {
            prior.push_back(entry);
        }
    }
    return prior;
}

// Arms the capture for one case and disarms it at the end, even when a check fails.
struct armed_log {
    armed_log() {
        logged.clear();
        glintfx::gltfx_log_set_sink(
            glintfx::gltfx_log_sink{&log_sink, nullptr, glintfx::gltfx_log_severity::trace});
    }
    ~armed_log() { glintfx::gltfx_log_set_sink(glintfx::gltfx_log_sink{}); }
    armed_log(const armed_log &) = delete;
    armed_log &operator=(const armed_log &) = delete;
};

// The two errors the consumer left, said in the order they were in the queue, as warn events of
// the draw2d category with the GL code in the field gl_error (vertex_stream_test.cpp, the twin).
[[nodiscard]] bool said_the_consumers_two_errors(GLenum first, GLenum second) {
    const std::vector<logged_event> prior = prior_errors_logged();
    if (prior.size() != 2U) {
        return false;
    }
    for (const logged_event &entry : prior) {
        if (entry.category != "draw2d" || entry.severity != glintfx::gltfx_log_severity::warn ||
            entry.field != "gl_error") {
            return false;
        }
    }
    return prior[0].value == first && prior[1].value == second;
}

} // namespace

GLINTFX_TEST(an_update_makes_the_context_current_before_the_first_gl_call) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    const owned_image patch = image_of({{255, 0, 0, 128}, {0, 255, 0, 255}}, 2U, 1U);
    const int calls_before = card.gl_calls;
    GLINTFX_CHECK(update_texture_object(*texture, k_two_by_one_at_1_2, view_of(patch),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK_EQ(context.gl_calls_at_last_current, calls_before);
    delete texture;
}

GLINTFX_TEST(a_context_that_cannot_be_made_current_passes_its_error_on_untouched) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    const owned_image patch = image_of({{255, 0, 0, 128}, {0, 255, 0, 255}}, 2U, 1U);
    context.fail = true;
    const int calls_before = card.gl_calls;
    const gltfx_rslt<void> result = update_texture_object(
        *texture, k_two_by_one_at_1_2, view_of(patch), default_batch_allocator());
    GLINTFX_CHECK(refused_as(result, gltfx_err_code::platform_failure, "context", 0));
    GLINTFX_CHECK_EQ(card.gl_calls, calls_before);
    delete texture;
}

// Level 0 is written at the rectangle, from tightly packed rows of the stored texels, into the
// texture, on unit 0, from no buffer, over a hostile unpack state.
GLINTFX_TEST(level_0_is_written_at_the_rectangle_with_the_stored_texels) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    const owned_image patch = image_of({{255, 0, 0, 128}, {0, 255, 0, 255}}, 2U, 1U);
    plant_hostile_state();
    GLINTFX_CHECK(update_texture_object(*texture, k_two_by_one_at_1_2, view_of(patch),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK_EQ(card.sub_uploads.size(), std::size_t{1}); // no reduced level to write
    const sub_upload sent = card.sub_uploads.empty() ? sub_upload{} : card.sub_uploads.front();
    GLINTFX_CHECK(same_rect(sent, 0, 1, 2, 2, 1));
    GLINTFX_CHECK(sent.format == k_rgba && sent.type == k_unsigned_byte);
    const std::vector<unsigned char> stored = {188, 0, 0, 128, 0, 255, 0, 255};
    GLINTFX_CHECK(sent.bytes == stored);
    GLINTFX_CHECK_EQ(sent.unpack.at(k_unpack_alignment), 1);
    GLINTFX_CHECK_EQ(sent.unpack.at(k_unpack_row_length), 0);
    GLINTFX_CHECK(sent.unpack_buffer == 0 && sent.bound_texture == texture->gl_name &&
                  sent.active_unit == k_texture0);
    delete texture;
}

GLINTFX_TEST(the_unpack_state_and_the_binding_are_left_as_create_leaves_them) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(8U, 8U, 1U), 8U, 8U), 3U);
    const owned_image patch = image_of(varied(3U, 2U, 9U), 3U, 2U);
    plant_hostile_state();
    GLINTFX_CHECK(update_texture_object(*texture, texel_rect{{2U, 4U}, {3U, 4U}}, view_of(patch),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK_EQ(card.unpack.at(k_unpack_alignment), 1);
    GLINTFX_CHECK_EQ(card.unpack.at(k_unpack_row_length), 0);
    GLINTFX_CHECK_EQ(card.unpack.at(k_unpack_skip_rows), 0);
    GLINTFX_CHECK_EQ(card.unpack.at(k_unpack_skip_pixels), 0);
    GLINTFX_CHECK(card.unpack_buffer == 0 && card.bound_texture == 0 &&
                  card.active_unit == k_texture0);
    delete texture;
}

// An 8 x 8 texture with 3 reduced levels, the 3 x 2 rectangle at (2, 3): level 1 touches columns
// and rows 1 to 2, level 2 columns and rows 0 to 1, level 3 its one texel (contas_t3b.py). Each is
// read from the kept texels with the row length of its level and the corner of its rectangle.
GLINTFX_TEST(each_reduced_level_is_written_at_the_texels_the_change_touches) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(8U, 8U, 1U), 8U, 8U), 3U);
    const owned_image patch = image_of(varied(3U, 2U, 9U), 3U, 2U);
    GLINTFX_CHECK(update_texture_object(*texture, texel_rect{{2U, 4U}, {3U, 4U}}, view_of(patch),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK_EQ(card.sub_uploads.size(), std::size_t{4});
    if (card.sub_uploads.size() == 4U) {
        GLINTFX_CHECK(same_rect(card.sub_uploads[0], 0, 2, 3, 3, 2));
        GLINTFX_CHECK(same_rect(card.sub_uploads[1], 1, 1, 1, 2, 2));
        GLINTFX_CHECK(same_rect(card.sub_uploads[2], 2, 0, 0, 2, 2));
        GLINTFX_CHECK(same_rect(card.sub_uploads[3], 3, 0, 0, 1, 1));
        GLINTFX_CHECK_EQ(card.sub_uploads[1].unpack.at(k_unpack_row_length), 4);
        GLINTFX_CHECK_EQ(card.sub_uploads[1].unpack.at(k_unpack_skip_pixels), 1);
        GLINTFX_CHECK_EQ(card.sub_uploads[1].unpack.at(k_unpack_skip_rows), 1);
        GLINTFX_CHECK_EQ(card.sub_uploads[2].unpack.at(k_unpack_row_length), 2);
        GLINTFX_CHECK_EQ(card.sub_uploads[3].unpack.at(k_unpack_row_length), 1);
    }
    delete texture;
}

namespace {

// The bytes of the texels of `rect` in one level of kept texels: the level starts at `offset` and
// has rows of `level_width` texels.
[[nodiscard]] std::vector<unsigned char> rect_bytes(std::span<const gltfx_rgba8> kept,
                                                    std::size_t offset, std::uint32_t level_width,
                                                    const texel_rect &rect) {
    std::vector<unsigned char> bytes;
    for (std::uint32_t row = rect.rows.first; row <= rect.rows.last; ++row) {
        for (std::uint32_t column = rect.columns.first; column <= rect.columns.last; ++column) {
            const gltfx_rgba8 texel =
                kept[offset + static_cast<std::size_t>(row) * level_width + column];
            bytes.insert(bytes.end(), {texel.red, texel.green, texel.blue, texel.alpha});
        }
    }
    return bytes;
}

} // namespace

// The oracle: updated, the texture keeps exactly the texels of a texture MADE from the whole new
// image, on every level; and the bytes written to each level are those texels, at the rectangle
// that level touches (levels at offsets 0, 64, 80 and 84, of widths 8, 4, 2 and 1).
GLINTFX_TEST(the_kept_texels_equal_those_of_a_texture_made_from_the_whole_new_image) {
    reset();
    const std::vector<gltfx_rgba8> before = varied(8U, 8U, 1U);
    const std::vector<gltfx_rgba8> patch_texels = varied(3U, 2U, 9U);
    const texel_rect at{{2U, 4U}, {3U, 4U}};
    texture_2d_impl *updated = made(image_of(before, 8U, 8U), 3U);
    texture_2d_impl *whole = made(image_of(pasted(before, 8U, patch_texels, at), 8U, 8U), 3U);
    card.sub_uploads.clear();
    GLINTFX_CHECK(update_texture_object(*updated, at, view_of(image_of(patch_texels, 3U, 2U)),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK_EQ(updated->kept.texels().size(), std::size_t{64 + 16 + 4 + 1});
    GLINTFX_CHECK(same_texels(updated->kept.texels(), whole->kept.texels()));
    const std::span<const gltfx_rgba8> expected = whole->kept.texels();
    GLINTFX_CHECK_EQ(card.sub_uploads.size(), std::size_t{4});
    if (card.sub_uploads.size() == 4U) {
        GLINTFX_CHECK(card.sub_uploads[0].bytes == rect_bytes(expected, 0U, 8U, at));
        GLINTFX_CHECK(card.sub_uploads[1].bytes ==
                      rect_bytes(expected, 64U, 4U, texel_rect{{1U, 2U}, {1U, 2U}}));
        GLINTFX_CHECK(card.sub_uploads[2].bytes ==
                      rect_bytes(expected, 80U, 2U, texel_rect{{0U, 1U}, {0U, 1U}}));
        GLINTFX_CHECK(card.sub_uploads[3].bytes ==
                      rect_bytes(expected, 84U, 1U, texel_rect{{0U, 0U}, {0U, 0U}}));
    }
    delete updated;
    delete whole;
}

GLINTFX_TEST(a_texture_without_reduced_levels_keeps_no_texels) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    GLINTFX_CHECK(texture->kept.texels().empty());
    delete texture;
}

// T3 (kept_texels.hpp, gltfx_texture_2d_desc::updatable): an updatable texture with reduced levels
// keeps the texels of every level, the very bytes the creation wrote, level after level (4 x 2,
// then 2 x 1, then 1 x 1: 11 texels), and its record says it is updatable.
GLINTFX_TEST(an_updatable_texture_with_reduced_levels_keeps_the_texels_it_uploaded) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 2U, 3U), 4U, 2U), 2U);
    GLINTFX_CHECK(texture->updatable);
    const std::span<const gltfx_rgba8> kept = texture->kept.texels();
    GLINTFX_CHECK_EQ(kept.size(), std::size_t{8 + 2 + 1});
    GLINTFX_CHECK(rect_bytes(kept, 0U, 11U, texel_rect{{0U, 10U}, {0U, 0U}}) == card.uploaded);
    delete texture;
}

// The leader's decision (T3-1, "Só quem declarar"): a texture made without updatable keeps NO
// texels, even with reduced levels, and its record says it is not updatable.
GLINTFX_TEST(a_texture_made_without_updatable_keeps_no_texels_even_with_reduced_levels) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 2U, 3U), 4U, 2U), 2U, false);
    GLINTFX_CHECK(!texture->updatable);
    GLINTFX_CHECK(texture->kept.texels().empty());
    GLINTFX_CHECK_EQ(card.uploaded.size(), std::size_t{44}); // (8 + 2 + 1) texels x 4 bytes
    delete texture;
}

// The first GL error after the writes names the update, with its GL code; the binding is left at 0.
GLINTFX_TEST(a_gl_error_after_the_writes_is_named_with_its_gl_code) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    const owned_image patch = image_of({{255, 0, 0, 128}, {0, 255, 0, 255}}, 2U, 1U);
    card.error_after_sub_upload = k_out_of_memory;
    GLINTFX_CHECK(refused_as(update_texture_object(*texture, k_two_by_one_at_1_2, view_of(patch),
                                                   default_batch_allocator()),
                             gltfx_err_code::out_of_memory, "texture_update", k_out_of_memory));
    GLINTFX_CHECK_EQ(card.bound_texture, 0U);
    card.error_queue.clear();
    card.error_after_sub_upload = k_invalid_operation;
    GLINTFX_CHECK(refused_as(update_texture_object(*texture, k_two_by_one_at_1_2, view_of(patch),
                                                   default_batch_allocator()),
                             gltfx_err_code::platform_failure, "texture_update",
                             k_invalid_operation));
    GLINTFX_CHECK_EQ(card.bound_texture, 0U);
    delete texture;
}

GLINTFX_TEST(a_stale_gl_error_is_not_blamed_on_the_update) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    const owned_image patch = image_of({{255, 0, 0, 128}, {0, 255, 0, 255}}, 2U, 1U);
    card.error_queue = {k_invalid_enum, k_invalid_operation};
    GLINTFX_CHECK(update_texture_object(*texture, k_two_by_one_at_1_2, view_of(patch),
                                        default_batch_allocator())
                      .has_value());
    delete texture;
}

// D-B3c-2: what the consumer left in the queue before an update is drained on entry and SAID in
// the log, never swallowed (W8 deep verification I-2, D-W8-2018).
GLINTFX_TEST(the_stale_errors_the_consumer_left_are_said_in_the_log_by_the_update) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    const owned_image patch = image_of({{255, 0, 0, 128}, {0, 255, 0, 255}}, 2U, 1U);
    const armed_log log;
    card.error_queue = {k_invalid_enum, k_invalid_operation};
    GLINTFX_CHECK(update_texture_object(*texture, k_two_by_one_at_1_2, view_of(patch),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK(said_the_consumers_two_errors(k_invalid_enum, k_invalid_operation));
    delete texture;
}

// The library's own memory: refused before any write, and the kept texels unchanged.
GLINTFX_TEST(the_library_running_out_of_memory_is_out_of_memory_with_no_write) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(8U, 8U, 1U), 8U, 8U), 3U);
    const std::vector<gltfx_rgba8> kept_before(texture->kept.texels().begin(),
                                               texture->kept.texels().end());
    const owned_image patch = image_of(varied(3U, 2U, 9U), 3U, 2U);
    const batch_allocator refusing{&refuse_everything, default_batch_allocator().release};
    GLINTFX_CHECK(refused_as(
        update_texture_object(*texture, texel_rect{{2U, 4U}, {3U, 4U}}, view_of(patch), refusing),
        gltfx_err_code::out_of_memory, "texture_update", 0));
    GLINTFX_CHECK(card.sub_uploads.empty());
    GLINTFX_CHECK(same_texels(texture->kept.texels(), kept_before));
    delete texture;
}

namespace {

// The blocks the counting allocator made, and those it made and did not free yet (T3-fix1, MU8 of
// the N1 review): the suite itself sees a converted block left behind, not only the leak sanitizer.
int g_made_blocks = 0;
int g_live_blocks = 0;

void *counting_reallocate(void *block, std::size_t bytes) noexcept {
    void *grown = std::realloc(block, bytes);
    if (block == nullptr && grown != nullptr) {
        ++g_made_blocks;
        ++g_live_blocks;
    }
    return grown;
}

void counting_release(void *block) noexcept {
    if (block != nullptr) {
        --g_live_blocks;
    }
    std::free(block);
}

constexpr batch_allocator k_counting{&counting_reallocate, &counting_release};

constexpr gltfx_rgba8 k_white{255, 255, 255, 255};

} // namespace

// contas_t3fix1.py: an 8 x 8 texture with 3 reduced levels and a 1 x 4 rectangle at (2, 0): level
// 1 touches column 1, rows 0 to 1 (taller than wide), levels 2 and 3 their texel (0, 0). Every
// level, level 0 too, is read from the kept texels with the row length of its level and the corner
// of its rectangle, and the texture keeps the texels of one made from the whole new image.
GLINTFX_TEST(a_rectangle_taller_than_wide_is_written_at_its_columns_and_rows) {
    reset();
    const std::vector<gltfx_rgba8> before = varied(8U, 8U, 1U);
    const std::vector<gltfx_rgba8> patch_texels = varied(1U, 4U, 9U);
    const texel_rect at{{2U, 2U}, {0U, 3U}};
    texture_2d_impl *updated = made(image_of(before, 8U, 8U), 3U);
    texture_2d_impl *whole = made(image_of(pasted(before, 8U, patch_texels, at), 8U, 8U), 3U);
    card.sub_uploads.clear();
    GLINTFX_CHECK(update_texture_object(*updated, at, view_of(image_of(patch_texels, 1U, 4U)),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK(same_texels(updated->kept.texels(), whole->kept.texels()));
    GLINTFX_CHECK_EQ(card.sub_uploads.size(), std::size_t{4});
    if (card.sub_uploads.size() == 4U) {
        GLINTFX_CHECK(same_rect(card.sub_uploads[0], 0, 2, 0, 1, 4));
        GLINTFX_CHECK(same_rect(card.sub_uploads[1], 1, 1, 0, 1, 2));
        GLINTFX_CHECK(same_rect(card.sub_uploads[2], 2, 0, 0, 1, 1));
        GLINTFX_CHECK(same_rect(card.sub_uploads[3], 3, 0, 0, 1, 1));
        GLINTFX_CHECK_EQ(card.sub_uploads[0].unpack.at(k_unpack_row_length), 8);
        GLINTFX_CHECK_EQ(card.sub_uploads[0].unpack.at(k_unpack_skip_pixels), 2);
        GLINTFX_CHECK(card.sub_uploads[0].bytes == rect_bytes(whole->kept.texels(), 0U, 8U, at));
        GLINTFX_CHECK(card.sub_uploads[1].bytes ==
                      rect_bytes(whole->kept.texels(), 64U, 4U, texel_rect{{1U, 1U}, {0U, 1U}}));
    }
    delete updated;
    delete whole;
}

// IMPORTANTE-2 of the N1 review: the card refusing the writing, by GL_INVALID_OPERATION and by
// GL_OUT_OF_MEMORY, leaves the kept texels exactly as they were before the call, and leaves no GL
// error behind (each of the 4 writes raised one here) to be blamed on a later call.
GLINTFX_TEST(a_writing_the_card_refuses_gives_the_kept_texels_back) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(8U, 8U, 1U), 8U, 8U), 3U);
    const std::vector<gltfx_rgba8> kept_before(texture->kept.texels().begin(),
                                               texture->kept.texels().end());
    const owned_image patch = image_of(varied(3U, 2U, 9U), 3U, 2U);
    for (const GLenum refusal : {k_invalid_operation, k_out_of_memory}) {
        card.error_queue.clear();
        card.error_after_sub_upload = refusal;
        const gltfx_rslt<void> result = update_texture_object(
            *texture, texel_rect{{2U, 4U}, {3U, 4U}}, view_of(patch), default_batch_allocator());
        GLINTFX_CHECK(result.has_error() &&
                      result.err().os_error_code() == static_cast<std::int64_t>(refusal));
        GLINTFX_CHECK(same_texels(texture->kept.texels(), kept_before));
        GLINTFX_CHECK(card.error_queue.empty()); // no flag left for a later call
    }
    delete texture;
}

// The reviewer's scenario (N1 of T3): a 4 x 4 black texture with 2 reduced levels. Update A, red
// 2 x 2 at (0, 0), is refused by the card; update B, white 1 x 1 at (1, 1), is accepted. B
// recomputes texel (0, 0) of levels 1 and 2 from the kept texels: what it sends, and what the
// texture keeps, are those of a texture made from the black image with ONLY the white texel. The
// red of A never reaches the card.
GLINTFX_TEST(a_refused_update_never_reaches_the_card_later) {
    reset();
    const std::vector<gltfx_rgba8> before(16U, gltfx_rgba8{0, 0, 0, 255});
    const texel_rect b_at{{1U, 1U}, {1U, 1U}};
    texture_2d_impl *texture = made(image_of(before, 4U, 4U), 2U);
    texture_2d_impl *only_b = made(image_of(pasted(before, 4U, {k_white}, b_at), 4U, 4U), 2U);
    const owned_image red =
        image_of(std::vector<gltfx_rgba8>(4U, gltfx_rgba8{255, 0, 0, 255}), 2U, 2U);
    card.error_after_sub_upload = k_invalid_operation;
    GLINTFX_CHECK(refused_as(update_texture_object(*texture, texel_rect{{0U, 1U}, {0U, 1U}},
                                                   view_of(red), default_batch_allocator()),
                             gltfx_err_code::platform_failure, "texture_update",
                             k_invalid_operation));
    card.error_queue.clear();
    card.error_after_sub_upload = 0;
    card.sub_uploads.clear();
    GLINTFX_CHECK(update_texture_object(*texture, b_at, view_of(image_of({k_white}, 1U, 1U)),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK(same_texels(texture->kept.texels(), only_b->kept.texels()));
    GLINTFX_CHECK_EQ(card.sub_uploads.size(), std::size_t{3});
    if (card.sub_uploads.size() == 3U) {
        GLINTFX_CHECK(card.sub_uploads[1].bytes ==
                      rect_bytes(only_b->kept.texels(), 16U, 2U, texel_rect{{0U, 0U}, {0U, 0U}}));
        GLINTFX_CHECK(card.sub_uploads[2].bytes ==
                      rect_bytes(only_b->kept.texels(), 20U, 1U, texel_rect{{0U, 0U}, {0U, 0U}}));
    }
    delete texture;
    delete only_b;
}

// MU8 of the N1 review: the converted texels are freed on every path, counted by the suite itself:
// accepted and refused by the card, with and without reduced levels (4 blocks made, none left).
GLINTFX_TEST(the_converted_texels_are_freed_on_every_path) {
    reset();
    g_made_blocks = 0;
    g_live_blocks = 0;
    texture_2d_impl *plain = made(image_of(varied(4U, 4U, 1U), 4U, 4U), 0U);
    texture_2d_impl *reduced = made(image_of(varied(8U, 8U, 1U), 8U, 8U), 3U);
    const owned_image patch = image_of(varied(3U, 2U, 9U), 3U, 2U);
    for (const GLenum error : {GLenum{0}, k_invalid_operation}) {
        card.error_queue.clear();
        card.error_after_sub_upload = error;
        for (texture_2d_impl *texture : {plain, reduced}) {
            const gltfx_rslt<void> result = update_texture_object(
                *texture, texel_rect{{1U, 3U}, {1U, 2U}}, view_of(patch), k_counting);
            GLINTFX_CHECK_EQ(result.has_value(), error == 0U);
            GLINTFX_CHECK_EQ(g_live_blocks, 0);
        }
    }
    GLINTFX_CHECK_EQ(g_made_blocks, 4);
    delete plain;
    delete reduced;
}

// IMPORTANTE-1 of the N1 review: the memory an updatable texture with reduced levels keeps is 4
// bytes for each texel of levels 0 to k (contas_t3fix1.py, section 2), about 4/3 of width x height
// for a square texture with every level, and nearly twice for a texture one texel high, never
// twice.
GLINTFX_TEST(the_kept_texels_are_nearly_twice_a_row_and_about_four_thirds_a_square) {
    reset();
    texture_2d_impl *row = made(image_of(varied(256U, 1U, 1U), 256U, 1U), 8U);
    texture_2d_impl *square = made(image_of(varied(16U, 16U, 1U), 16U, 16U), 4U);
    GLINTFX_CHECK_EQ(row->kept.texels().size(), std::size_t{511}); // 256 + 128 + ... + 1
    GLINTFX_CHECK(row->kept.texels().size() < std::size_t{2} * 256U);
    GLINTFX_CHECK_EQ(square->kept.texels().size(), std::size_t{341}); // 256 + 64 + 16 + 4 + 1
    delete row;
    delete square;
}

// API-CONV-BORROWED-SPAN (docs/api-conventions.md R11): the pixels lent to the making and to an
// update are read only during the call, and nothing the call sent to the card or kept changes
// afterwards. Each case overwrites the image right after the call, then calls the library again:
// an update, which writes to the card the rectangles it touches, recomputed from the texels the
// texture keeps, or another making. Then the case reads the texture the fake card holds: what the
// making sent with glTexImage2D, with every later glTexSubImage2D to that texture written over
// it. After an update, it also reads the texels the texture keeps for its next update. Both are
// still those of a texture made out of images nobody overwrote (for an update, the oracle of
// the_kept_texels_equal_those_of_a_texture_made_from_the_whole_new_image). A library that kept a
// pointer to the image and read it later would put the overwritten bytes in. The texture made for
// the comparison comes after that reading, never between the call and the later call that would
// read a kept pointer. The image is overwritten, never freed: reading freed memory is undefined
// behaviour and can pass by chance.
namespace {

// Every byte of `image` overwritten with 0x5A.
void overwrite(owned_image &image) {
    for (std::byte &byte : image.bytes) {
        byte = std::byte{0x5A};
    }
}

// The texture the fake card holds once `writes` land on `sent`, the bytes the making sent with
// glTexImage2D, level after level: each glTexSubImage2D replaces its rectangle of its level. The
// texture is the 8 x 8 one of these cases, with three reduced levels: level k is 8 >> k texels on
// a side and starts after the levels before it, at texel offsets 0, 64, 80 and 84. A write that
// does not fit that texture gives back nothing, which no texture equals.
[[nodiscard]] std::vector<unsigned char> held_by_the_card(std::vector<unsigned char> sent,
                                                          const std::vector<sub_upload> &writes) {
    constexpr std::size_t k_texels = 64U + 16U + 4U + 1U;
    if (sent.size() != k_texels * 4U) {
        return {};
    }
    for (const sub_upload &write : writes) {
        if (write.level < 0 || write.level > 3 || write.x < 0 || write.y < 0 || write.width < 0 ||
            write.height < 0) {
            return {};
        }
        std::size_t side = 8U;
        std::size_t start = 0U;
        for (GLint level = 0; level < write.level; ++level) {
            start += side * side;
            side /= 2U;
        }
        const auto x = static_cast<std::size_t>(write.x);
        const auto y = static_cast<std::size_t>(write.y);
        const auto width = static_cast<std::size_t>(write.width);
        const auto height = static_cast<std::size_t>(write.height);
        if (x + width > side || y + height > side || write.bytes.size() != width * height * 4U) {
            return {};
        }
        for (std::size_t row = 0U; row < height; ++row) {
            for (std::size_t byte = 0U; byte < width * 4U; ++byte) {
                sent[((start + ((y + row) * side) + x) * 4U) + byte] =
                    write.bytes[(row * width * 4U) + byte];
            }
        }
    }
    return sent;
}

// Whether a glTexImage2D the card received since `card.uploaded_to` was last cleared went to the
// texture named `name`: a whole level sent to it again, which held_by_the_card() would not see.
[[nodiscard]] bool whole_level_sent_to(GLuint name) {
    for (const GLuint target : card.uploaded_to) {
        if (target == name) {
            return true;
        }
    }
    return false;
}

// The glTexSubImage2D calls the card received for the texture named `name`, in order.
[[nodiscard]] std::vector<sub_upload> rectangles_sent_to(GLuint name) {
    std::vector<sub_upload> to_it;
    for (const sub_upload &write : card.sub_uploads) {
        if (write.bound_texture == name) {
            to_it.push_back(write);
        }
    }
    return to_it;
}

} // namespace

GLINTFX_TEST(the_image_lent_to_the_making_is_read_only_during_it) {
    reset();
    const std::vector<gltfx_rgba8> before = varied(8U, 8U, 1U);
    const std::vector<gltfx_rgba8> patch_texels = varied(3U, 2U, 9U);
    const texel_rect at{{2U, 4U}, {3U, 4U}};
    owned_image lent = image_of(before, 8U, 8U);
    texture_2d_impl *updated = made(lent, 3U);
    const std::vector<unsigned char> sent = card.uploaded;
    card.sub_uploads.clear();
    overwrite(lent);
    GLINTFX_CHECK(update_texture_object(*updated, at, view_of(image_of(patch_texels, 3U, 2U)),
                                        default_batch_allocator())
                      .has_value());
    // The update writes rectangles only: a whole level sent again would replace what the card
    // holds, and held_by_the_card() would not see it.
    GLINTFX_CHECK(card.uploaded == sent);
    const std::vector<unsigned char> held = held_by_the_card(sent, card.sub_uploads);
    card.uploaded.clear();
    texture_2d_impl *whole = made(image_of(pasted(before, 8U, patch_texels, at), 8U, 8U), 3U);
    GLINTFX_CHECK(held == card.uploaded);
    GLINTFX_CHECK(same_texels(updated->kept.texels(), whole->kept.texels()));
    delete updated;
    delete whole;
}

GLINTFX_TEST(the_image_lent_to_an_update_is_read_only_during_it) {
    reset();
    const std::vector<gltfx_rgba8> before = varied(8U, 8U, 1U);
    const std::vector<gltfx_rgba8> first_patch = varied(3U, 2U, 9U);
    const std::vector<gltfx_rgba8> second_patch = varied(2U, 2U, 5U);
    const texel_rect first_at{{2U, 4U}, {3U, 4U}};
    const texel_rect second_at{{5U, 6U}, {0U, 1U}};
    // The image of the making is kept intact here: only the update's image is overwritten.
    const owned_image base = image_of(before, 8U, 8U);
    texture_2d_impl *updated = made(base, 3U);
    const std::vector<unsigned char> sent = card.uploaded;
    card.sub_uploads.clear();
    owned_image lent = image_of(first_patch, 3U, 2U);
    GLINTFX_CHECK(
        update_texture_object(*updated, first_at, view_of(lent), default_batch_allocator())
            .has_value());
    overwrite(lent);
    GLINTFX_CHECK(update_texture_object(*updated, second_at,
                                        view_of(image_of(second_patch, 2U, 2U)),
                                        default_batch_allocator())
                      .has_value());
    // As in the case above: the updates write rectangles only.
    GLINTFX_CHECK(card.uploaded == sent);
    const std::vector<unsigned char> held = held_by_the_card(sent, card.sub_uploads);
    const std::vector<gltfx_rgba8> after =
        pasted(pasted(before, 8U, first_patch, first_at), 8U, second_patch, second_at);
    card.uploaded.clear();
    texture_2d_impl *whole = made(image_of(after, 8U, 8U), 3U);
    GLINTFX_CHECK(held == card.uploaded);
    GLINTFX_CHECK(same_texels(updated->kept.texels(), whole->kept.texels()));
    delete updated;
    delete whole;
}

// The later call is another making: texture A is made from `lent`, `lent` is overwritten, and
// texture B is made from the same, overwritten, `lent`. What the card holds of A is still the
// texture made from the image as it was lent: a library that kept the pointer to A's image and
// read it in the next making would send the overwritten bytes to A.
GLINTFX_TEST(the_image_lent_to_the_making_is_not_read_again_by_a_later_making) {
    reset();
    const std::vector<gltfx_rgba8> texels = varied(8U, 8U, 1U);
    owned_image lent = image_of(texels, 8U, 8U);
    texture_2d_impl *first = made(lent, 3U);
    const std::vector<unsigned char> sent = card.uploaded;
    card.uploaded_to.clear();
    card.sub_uploads.clear();
    overwrite(lent);
    texture_2d_impl *second = made(lent, 3U);
    // B's making sends whole levels, and none of them may go to A.
    GLINTFX_CHECK(!whole_level_sent_to(first->gl_name));
    const std::vector<unsigned char> held =
        held_by_the_card(sent, rectangles_sent_to(first->gl_name));
    card.uploaded.clear();
    texture_2d_impl *intact = made(image_of(texels, 8U, 8U), 3U);
    GLINTFX_CHECK(held == card.uploaded);
    delete first;
    delete second;
    delete intact;
}

// kept_bytes (R2D-TEXTURE-KEPT-BYTES, P1): the bytes the record keeps, row by row, with the values
// of the order's table (Emenda 2) and of the audit's section 4 and 9. The expected values are
// constants written here; the oracle below is a loop of its own, in uint64_t, from width, height
// and the reduced levels. A row that is not updatable, or has no reduced level, keeps nothing.
namespace {

struct kept_case {
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t reduced_levels;
    bool updatable;
    std::uint64_t expected_bytes;
};

constexpr kept_case k_kept_cases[] = {
    {256U, 1U, 8U, true, 2044U},    {1024U, 1024U, 10U, true, 5592404U},
    {4096U, 2U, 12U, true, 49148U}, {3U, 5U, 2U, true, 72U},
    {64U, 64U, 3U, true, 21760U},   {1U, 1U, 0U, true, 0U},
    {1U, 1U, 0U, false, 0U},        {3U, 5U, 2U, false, 0U},
    {64U, 64U, 0U, false, 0U},      {64U, 64U, 6U, false, 0U},
};
static_assert(std::size(k_kept_cases) == 10, "the kept_bytes table has ten rows");

// The count of the order's A1 to A3, by a loop over levels 0 to k, from width, height and k.
[[nodiscard]] std::uint64_t kept_bytes_oracle(const kept_case &row) {
    if (!row.updatable || row.reduced_levels == 0U) {
        return 0U;
    }
    std::uint64_t texels = 0U;
    for (std::uint32_t level = 0U; level <= row.reduced_levels; ++level) {
        const std::uint64_t width = std::max<std::uint64_t>(1U, std::uint64_t{row.width} >> level);
        const std::uint64_t height =
            std::max<std::uint64_t>(1U, std::uint64_t{row.height} >> level);
        texels += width * height;
    }
    return 4U * texels;
}

} // namespace

GLINTFX_TEST(kept_bytes_of_each_row_of_the_table_is_the_count_of_the_order) {
    std::size_t checked = 0U;
    for (const kept_case &row : k_kept_cases) {
        reset();
        texture_2d_impl *texture =
            made(image_of(varied(row.width, row.height, 1U), row.width, row.height),
                 row.reduced_levels, row.updatable);
        GLINTFX_CHECK(texture != nullptr);
        if (texture != nullptr) {
            GLINTFX_CHECK_EQ(static_cast<std::uint64_t>(texture->kept.byte_count()),
                             row.expected_bytes);
            GLINTFX_CHECK_EQ(kept_bytes_oracle(row), row.expected_bytes);
            ++checked;
            delete texture;
        }
    }
    GLINTFX_CHECK_EQ(checked, std::size(k_kept_cases));
    std::printf("kept_bytes: casos=%zu\n", checked);
}

// A5: the count is the same before an accepted update, after it, and after a refused one. The
// 64 x 64 texture with 6 reduced levels keeps 21 844 bytes (the audit's section 9).
GLINTFX_TEST(kept_bytes_do_not_change_with_an_accepted_or_a_refused_update) {
    reset();
    texture_2d_impl *texture = made(image_of(varied(64U, 64U, 1U), 64U, 64U), 6U);
    GLINTFX_CHECK(texture != nullptr);
    if (texture == nullptr) {
        return;
    }
    GLINTFX_CHECK_EQ(texture->kept.byte_count(), std::size_t{21844});
    const owned_image patch = image_of(varied(3U, 2U, 9U), 3U, 2U);
    GLINTFX_CHECK(update_texture_object(*texture, texel_rect{{2U, 4U}, {3U, 4U}}, view_of(patch),
                                        default_batch_allocator())
                      .has_value());
    GLINTFX_CHECK_EQ(texture->kept.byte_count(), std::size_t{21844});
    card.error_after_sub_upload = k_out_of_memory;
    GLINTFX_CHECK(!update_texture_object(*texture, texel_rect{{2U, 4U}, {3U, 4U}}, view_of(patch),
                                         default_batch_allocator())
                       .has_value());
    GLINTFX_CHECK_EQ(texture->kept.byte_count(), std::size_t{21844});
    delete texture;
}
