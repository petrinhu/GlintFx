// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/embedded_program.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/field.hpp>
#include <glintfx/core/log/severity.hpp>

#include "core/log/emit.hpp"
#include "draw2d/clip_shape_glsl.hpp"

namespace glintfx::draw2d {

namespace {

using render::GLchar;
using render::GLenum;
using render::GLint;
using render::GLsizei;
using render::GLuint;

// The values of the vendored registry (third_party/khronos/gl.xml), declared here because the
// generated loader carries functions, not constants.
constexpr GLenum k_gl_fragment_shader = 0x8B30;
constexpr GLenum k_gl_vertex_shader = 0x8B31;
constexpr GLenum k_gl_compile_status = 0x8B81;
constexpr GLenum k_gl_link_status = 0x8B82;
constexpr GLenum k_gl_info_log_length = 0x8B84;

// Position in PIXELS to clip space: top-left origin, y down, as the corner roles of core/quad.hpp.
constexpr char k_vertex_source[] =
    "#version 330 core\n"
    "layout(location = 0) in vec2 a_position;\n"
    "layout(location = 1) in vec2 a_texcoord;\n"
    "layout(location = 2) in vec4 a_color;\n"
    "layout(location = 3) in float a_texcoord_q;\n"
    "uniform vec2 u_viewport_pixels;\n"
    "out vec3 v_texcoord;\n"
    "out vec4 v_color;\n"
    "void main() {\n"
    "    vec2 clip = vec2(a_position.x / u_viewport_pixels.x * 2.0 - 1.0,\n"
    "                     1.0 - a_position.y / u_viewport_pixels.y * 2.0);\n"
    "    gl_Position = vec4(clip, 0.0, 1.0);\n"
    "    v_texcoord = vec3(a_texcoord, a_texcoord_q);\n"
    "    v_color = a_color;\n"
    "}\n";

// The color is already premultiplied (triangle_batch.hpp). A TEXTURED run (`u_textured` = 1,
// T4b-B1, D-W8-473) multiplies it by the texel, read PROJECTIVELY: textureProj divides (u q, v q)
// by q (projective_quad.hpp). A SILHOUETTE (`u_textured` = 2, R2D-SPRITE-SHADE H3b-3) multiplies it
// by the ALPHA of the texel alone: the texture is the shape, the color is the tint's. The texel
// comes out linear and premultiplied (the texture is stored sRGB with the premultiplied color
// encoded, pixel_premultiply.hpp), so the product is the tint of gltfx_texture_paint applied as
// texture_region.hpp promises. With the context option `srgb_framebuffer` ON the surface encodes
// for us and the color is written as it is; with it OFF
// (`u_encode_srgb` = 1) the program encodes to sRGB before the blend does its work, which is what
// most 2D libraries do (D-W7D-12): un-premultiply, encode the straight color, premultiply again.
// After the texel and before the encoding, a stencil pass of shadow_group.hpp may discard the
// fragment by its alpha (`u_stencil_discard`, embedded_program.hpp; R2D-SPRITE-SHADE H3a).
constexpr char k_fragment_source[] =
    "#version 330 core\n"
    "in vec3 v_texcoord;\n"
    "in vec4 v_color;\n"
    "uniform int u_encode_srgb;\n"
    "uniform int u_textured;\n"
    "uniform sampler2D u_texture;\n"
    "uniform int u_stencil_discard;\n"
    "#ifdef CLIP_SHAPE\n"
    "uniform vec2 u_viewport_pixels;\n"
    "#endif\n"
    "out vec4 frag_color;\n"
    // pixel_art_texel: the technique (a seam band one screen pixel wide, measured with fwidth on
    // the texel coordinate) was learned by reading prior art, SDL3's pixel-art scale mode (zlib
    // licence, read on the web, nothing copied; GODS_LAWS.md GL-29). The formula and each of its
    // limits are derived in docs/auditoria-api-texture-pixel-art.md, section 2.
    "vec4 pixel_art_texel(vec3 tc) {\n"
    "    vec2 uv = tc.xy / tc.z;\n"
    "    vec2 size = vec2(textureSize(u_texture, 0));\n"
    "    vec2 t = uv * size;\n"
    "    vec2 base = floor(t) + 0.5;\n"
    "    vec2 d = t - base;\n"
    "    vec2 f = fwidth(t);\n"
    "    vec2 w = clamp(f - 0.125 * f * (1.0 - f), vec2(1.0 / 65536.0), vec2(1.0));\n"
    "    vec2 r = clamp((d - 0.5) / w + 0.5, 0.0, 1.0);\n"
    "    vec2 l = clamp((-d - 0.5) / w + 0.5, 0.0, 1.0);\n"
    "    return textureGrad(u_texture, (base + r - l) / size, dFdx(uv), dFdy(uv));\n"
    "}\n"
    "void main() {\n"
    "    vec4 color = v_color;\n"
    "    if (u_textured == 1) {\n"
    "        color *= textureProj(u_texture, v_texcoord);\n"
    "    }\n"
    "    if (u_textured == 2) {\n"
    "        color *= textureProj(u_texture, v_texcoord).a;\n"
    "    }\n"
    "    if (u_textured == 3) {\n"
    "        color *= pixel_art_texel(v_texcoord);\n"
    "    }\n"
    "    if (u_textured == 4) {\n"
    "        color *= pixel_art_texel(v_texcoord).a;\n"
    "    }\n"
    "#ifdef CLIP_SHAPE\n"
    "    color *= clip_coverage(vec2(gl_FragCoord.x, u_viewport_pixels.y - gl_FragCoord.y));\n"
    "#endif\n"
    "    if (u_stencil_discard == 1 && color.a < 0.5 / 255.0) {\n"
    "        discard;\n"
    "    }\n"
    "    if (u_stencil_discard == 2 && color.a < 1.0 - 0.5 / 255.0) {\n"
    "        discard;\n"
    "    }\n"
    "    if (u_encode_srgb != 0 && color.a > 0.0) {\n"
    "        vec3 straight = color.rgb / color.a;\n"
    "        vec3 low = straight * 12.92;\n"
    "        vec3 high = 1.055 * pow(straight, vec3(1.0 / 2.4)) - 0.055;\n"
    "        color.rgb = mix(low, high, step(vec3(0.0031308), straight)) * color.a;\n"
    "    }\n"
    "    frag_color = color;\n"
    "}\n";

// The frame program (N5a). The vertex stage passes the limits of the read to the fragment, flat:
// the four corners of one tile carry the same limits.
constexpr char k_frame_vertex_source[] =
    "#version 330 core\n"
    "layout(location = 0) in vec2 a_position;\n"
    "layout(location = 1) in vec2 a_texcoord;\n"
    "layout(location = 2) in vec4 a_color;\n"
    "layout(location = 3) in float a_texcoord_q;\n"
    "layout(location = 4) in vec4 a_limits;\n"
    "uniform vec2 u_viewport_pixels;\n"
    "out vec3 v_texcoord;\n"
    "out vec4 v_color;\n"
    "flat out vec4 v_limits;\n"
    "void main() {\n"
    "    vec2 clip = vec2(a_position.x / u_viewport_pixels.x * 2.0 - 1.0,\n"
    "                     1.0 - a_position.y / u_viewport_pixels.y * 2.0);\n"
    "    gl_Position = vec4(clip, 0.0, 1.0);\n"
    "    v_texcoord = vec3(a_texcoord, a_texcoord_q);\n"
    "    v_color = a_color;\n"
    "    v_limits = a_limits;\n"
    "}\n";

// The same colour rules as the common fragment, with the coordinate read between the limits. The
// derivatives are taken from the unclamped coordinate, outside any branch (uniform control flow).
// The pixel-art cases (u_textured 3 and 4) take the snapped coordinate first, then clamp it.
constexpr char k_frame_fragment_source[] =
    "#version 330 core\n"
    "in vec3 v_texcoord;\n"
    "in vec4 v_color;\n"
    "flat in vec4 v_limits;\n"
    "uniform int u_encode_srgb;\n"
    "uniform int u_textured;\n"
    "uniform sampler2D u_texture;\n"
    "uniform int u_stencil_discard;\n"
    "#ifdef CLIP_SHAPE\n"
    "uniform vec2 u_viewport_pixels;\n"
    "#endif\n"
    "out vec4 frag_color;\n"
    "void main() {\n"
    "    vec2 uv = v_texcoord.xy / v_texcoord.z;\n"
    "    vec2 ddx_uv = dFdx(uv);\n"
    "    vec2 ddy_uv = dFdy(uv);\n"
    "    vec2 size = vec2(textureSize(u_texture, 0));\n"
    "    vec2 t = uv * size;\n"
    "    vec2 base = floor(t) + 0.5;\n"
    "    vec2 d = t - base;\n"
    "    vec2 f = fwidth(t);\n"
    "    vec2 w = clamp(f - 0.125 * f * (1.0 - f), vec2(1.0 / 65536.0), vec2(1.0));\n"
    "    vec2 r = clamp((d - 0.5) / w + 0.5, 0.0, 1.0);\n"
    "    vec2 l = clamp((-d - 0.5) / w + 0.5, 0.0, 1.0);\n"
    "    vec2 snapped = (base + r - l) / size;\n"
    "    vec2 before_clamp = u_textured >= 3 ? snapped : uv;\n"
    "    vec2 read_uv = clamp(before_clamp, v_limits.xy, v_limits.zw);\n"
    "    vec4 color = v_color;\n"
    "    if (u_textured == 1 || u_textured == 3) {\n"
    "        color *= textureGrad(u_texture, read_uv, ddx_uv, ddy_uv);\n"
    "    }\n"
    "    if (u_textured == 2 || u_textured == 4) {\n"
    "        color *= textureGrad(u_texture, read_uv, ddx_uv, ddy_uv).a;\n"
    "    }\n"
    "#ifdef CLIP_SHAPE\n"
    "    color *= clip_coverage(vec2(gl_FragCoord.x, u_viewport_pixels.y - gl_FragCoord.y));\n"
    "#endif\n"
    "    if (u_stencil_discard == 1 && color.a < 0.5 / 255.0) {\n"
    "        discard;\n"
    "    }\n"
    "    if (u_stencil_discard == 2 && color.a < 1.0 - 0.5 / 255.0) {\n"
    "        discard;\n"
    "    }\n"
    "    if (u_encode_srgb != 0 && color.a > 0.0) {\n"
    "        vec3 straight = color.rgb / color.a;\n"
    "        vec3 low = straight * 12.92;\n"
    "        vec3 high = 1.055 * pow(straight, vec3(1.0 / 2.4)) - 0.055;\n"
    "        color.rgb = mix(low, high, step(vec3(0.0031308), straight)) * color.a;\n"
    "    }\n"
    "    frag_color = color;\n"
    "}\n";

// Sends the refusal to the log sink as the event draw2d_program_rejected: the driver's message
// (already read into `text`, empty when the refusal was not the driver's own), the boolean that
// says whether it was cut, and the token that says why. The message never enters the error.
void report_rejection(std::string_view reason, std::string_view text, bool truncated) noexcept {
    const std::array<gltfx_log_field, 3> fields = {
        gltfx_log_field{k_driver_log_field, gltfx_log_value::make_text(text)},
        gltfx_log_field{k_driver_log_truncated_field, gltfx_log_value::make_boolean(truncated)},
        gltfx_log_field{k_reason_field, gltfx_log_value::make_text(reason)},
    };
    log_emit_fields(gltfx_log_severity::err, "draw2d", k_program_rejected_event, fields);
}

[[nodiscard]] gltfx_err rejection(std::string_view token) noexcept {
    return gltfx_err(gltfx_err_code::platform_failure).with_rejected_value(token);
}

using driver_log_buffer = std::array<char, k_driver_log_capacity>;

struct driver_log_reading {
    std::string_view text;
    bool truncated = false;
};

// The driver's message for a shader (`is_program` false) or a program, cut to the stack buffer. It
// is truncated when the driver's own GL_INFO_LOG_LENGTH (terminator included) is larger than the
// buffer.
[[nodiscard]] driver_log_reading read_driver_log(const render::gl_function_table &gl, GLuint object,
                                                 bool is_program,
                                                 driver_log_buffer &buffer) noexcept {
    GLint full_length = 0;
    GLsizei length = 0;
    const auto capacity = static_cast<GLsizei>(buffer.size());
    if (is_program) {
        gl.glGetProgramiv(object, k_gl_info_log_length, &full_length);
        gl.glGetProgramInfoLog(object, capacity, &length, buffer.data());
    } else {
        gl.glGetShaderiv(object, k_gl_info_log_length, &full_length);
        gl.glGetShaderInfoLog(object, capacity, &length, buffer.data());
    }
    if (length < 0) {
        length = 0;
    }
    if (static_cast<std::size_t>(length) >= buffer.size()) {
        length = static_cast<GLsizei>(buffer.size() - 1);
    }
    return {std::string_view(buffer.data(), static_cast<std::size_t>(length)),
            full_length > capacity};
}

// Compiles one shader. On failure the shader is deleted, the driver's message is logged and the
// error carries `token`.
[[nodiscard]] gltfx_rslt<GLuint> compile_shader(const render::gl_function_table &gl, GLenum type,
                                                const char *source,
                                                std::string_view token) noexcept {
    const GLuint shader = gl.glCreateShader(type);
    if (shader == 0) {
        report_rejection(k_reason_create_shader_returned_zero, "", false);
        return gltfx_rslt<GLuint>::err(rejection(token));
    }
    gl.glShaderSource(shader, 1, &source, nullptr);
    gl.glCompileShader(shader);
    GLint status = 0;
    gl.glGetShaderiv(shader, k_gl_compile_status, &status);
    if (status != 1) {
        driver_log_buffer buffer{};
        const driver_log_reading reading = read_driver_log(gl, shader, false, buffer);
        report_rejection(k_reason_shader_compile_failed, reading.text, reading.truncated);
        gl.glDeleteShader(shader);
        return gltfx_rslt<GLuint>::err(rejection(token));
    }
    return gltfx_rslt<GLuint>::ok(shader);
}

struct shader_pair {
    GLuint vertex = 0;
    GLuint fragment = 0;
};

// Compiles the vertex and the fragment shader (D-B7-1, Extract Function): when the second fails the
// first is deleted, so a refusal leaves no shader alive.
[[nodiscard]] gltfx_rslt<shader_pair> compile_both_shaders(const render::gl_function_table &gl,
                                                           const char *vertex_source,
                                                           const char *fragment_source) noexcept {
    const gltfx_rslt<GLuint> vertex =
        compile_shader(gl, k_gl_vertex_shader, vertex_source, k_reject_vertex_shader);
    if (vertex.has_error()) {
        return gltfx_rslt<shader_pair>::err(vertex.err());
    }
    const gltfx_rslt<GLuint> fragment =
        compile_shader(gl, k_gl_fragment_shader, fragment_source, k_reject_fragment_shader);
    if (fragment.has_error()) {
        gl.glDeleteShader(vertex.value());
        return gltfx_rslt<shader_pair>::err(fragment.err());
    }
    return gltfx_rslt<shader_pair>::ok(shader_pair{vertex.value(), fragment.value()});
}

// Links the two compiled shaders into a program. A refusal deletes the shaders (and the program)
// and carries the token program_link; a linked program has its shaders detached and deleted (a
// deleted shader stays alive while attached, so detach first).
[[nodiscard]] gltfx_rslt<GLuint> link_program(const render::gl_function_table &gl,
                                              const shader_pair &shaders) noexcept {
    const GLuint program = gl.glCreateProgram();
    if (program == 0) {
        // Nothing to attach to: do not call attach/link/get on program 0 (each would leave
        // GL_INVALID_VALUE in the consumer's error queue, R-B3). Free the shaders and refuse.
        report_rejection(k_reason_create_program_returned_zero, "", false);
        gl.glDeleteShader(shaders.vertex);
        gl.glDeleteShader(shaders.fragment);
        return gltfx_rslt<GLuint>::err(rejection(k_reject_program_link));
    }
    gl.glAttachShader(program, shaders.vertex);
    gl.glAttachShader(program, shaders.fragment);
    gl.glLinkProgram(program);
    GLint status = 0;
    gl.glGetProgramiv(program, k_gl_link_status, &status);
    if (status != 1) {
        driver_log_buffer buffer{};
        const driver_log_reading reading = read_driver_log(gl, program, true, buffer);
        report_rejection(k_reason_program_link_failed, reading.text, reading.truncated);
        gl.glDeleteProgram(program);
        gl.glDeleteShader(shaders.vertex);
        gl.glDeleteShader(shaders.fragment);
        return gltfx_rslt<GLuint>::err(rejection(k_reject_program_link));
    }
    gl.glDetachShader(program, shaders.vertex);
    gl.glDetachShader(program, shaders.fragment);
    gl.glDeleteShader(shaders.vertex);
    gl.glDeleteShader(shaders.fragment);
    return gltfx_rslt<GLuint>::ok(program);
}

} // namespace

std::string_view embedded_vertex_shader_source() noexcept {
    return std::string_view(k_vertex_source, sizeof(k_vertex_source) - 1);
}

std::string_view embedded_fragment_shader_source() noexcept {
    return std::string_view(k_fragment_source, sizeof(k_fragment_source) - 1);
}

namespace {

// Compiles and links one pair of sources and looks up the uniforms the draw reads. Both programs
// go through here, so a refusal of either leaves no object alive.
gltfx_rslt<embedded_program> create_from_sources(const render::gl_function_table &gl,
                                                 const char *vertex_source,
                                                 const char *fragment_source) noexcept {
    const gltfx_rslt<shader_pair> shaders =
        compile_both_shaders(gl, vertex_source, fragment_source);
    if (shaders.has_error()) {
        return gltfx_rslt<embedded_program>::err(shaders.err());
    }
    const gltfx_rslt<GLuint> program = link_program(gl, shaders.value());
    if (program.has_error()) {
        return gltfx_rslt<embedded_program>::err(program.err());
    }
    embedded_program result;
    result.program = program.value();
    result.viewport_location = gl.glGetUniformLocation(result.program, "u_viewport_pixels");
    result.encode_srgb_location = gl.glGetUniformLocation(result.program, "u_encode_srgb");
    result.textured_location = gl.glGetUniformLocation(result.program, "u_textured");
    result.texture_location = gl.glGetUniformLocation(result.program, "u_texture");
    result.stencil_discard_location = gl.glGetUniformLocation(result.program, "u_stencil_discard");
    return gltfx_rslt<embedded_program>::ok(result);
}

} // namespace

std::string_view frame_vertex_shader_source() noexcept {
    return std::string_view(k_frame_vertex_source, sizeof(k_frame_vertex_source) - 1);
}

std::string_view frame_fragment_shader_source() noexcept {
    return std::string_view(k_frame_fragment_source, sizeof(k_frame_fragment_source) - 1);
}

gltfx_rslt<embedded_program> create_embedded_program(const render::gl_function_table &gl) noexcept {
    return create_from_sources(gl, k_vertex_source, k_fragment_source);
}

// The clip variant (R2D-CLIP-SHAPE F3b3): the common fragment with the define and the snippet
// spliced after its version line. The buffer is the caller's, and it lives until the compile is
// done.
namespace {

constexpr std::size_t k_clip_fragment_capacity = 16384;
constexpr std::string_view k_version_line = "#version 330 core\n";
constexpr std::string_view k_clip_define = "#define CLIP_SHAPE 1\n";
constexpr std::string_view k_reject_clip_block = "clip_block";

// Appends `text` to buf at pos. False, with nothing written, when it does not fit.
bool append_text(std::array<char, k_clip_fragment_capacity> &buf, std::size_t &pos,
                 std::string_view text) noexcept {
    if (text.size() > buf.size() - pos) {
        return false;
    }
    std::copy(text.begin(), text.end(), buf.begin() + static_cast<std::ptrdiff_t>(pos));
    pos += text.size();
    return true;
}

// Writes the clip fragment of `source` (a fragment that starts with the version line), NUL
// terminated. Returns false when the buffer is too small.
bool assemble_clip_fragment(std::array<char, k_clip_fragment_capacity> &buf,
                            std::string_view source) noexcept {
    const std::string_view body = source.substr(k_version_line.size());
    std::size_t pos = 0;
    if (!append_text(buf, pos, k_version_line) || !append_text(buf, pos, k_clip_define) ||
        !append_text(buf, pos, clip_shape_glsl_source()) || !append_text(buf, pos, body)) {
        return false;
    }
    if (pos >= buf.size()) {
        return false;
    }
    buf[pos] = '\0';
    return true;
}

// Assembles the clip fragment of `fragment_source`, builds it with `vertex_source` and binds the
// clip block. With `owner` null the block gets its own buffer; otherwise it shares the owner's
// (R2D-CLIP-SHAPE F3). The buffer of the text lives until the compile is done.
gltfx_rslt<embedded_program> create_clip_from_sources(const render::gl_function_table &gl,
                                                      const char *vertex_source,
                                                      std::string_view fragment_source,
                                                      const clip_block_binding *owner) noexcept {
    std::array<char, k_clip_fragment_capacity> text{};
    if (!assemble_clip_fragment(text, fragment_source)) {
        return gltfx_rslt<embedded_program>::err(rejection(k_reject_program_link));
    }
    gltfx_rslt<embedded_program> built = create_from_sources(gl, vertex_source, text.data());
    if (built.has_error()) {
        return built;
    }
    embedded_program program = built.value();
    program.clip_block = owner == nullptr ? bind_clip_block(gl, program.program)
                                          : bind_shared_clip_block(gl, program.program, *owner);
    if (program.clip_block.refusal != clip_block_refusal::none) {
        destroy_embedded_program(gl, program);
        return gltfx_rslt<embedded_program>::err(rejection(k_reject_clip_block));
    }
    return gltfx_rslt<embedded_program>::ok(program);
}

} // namespace

gltfx_rslt<embedded_program> create_clip_program(const render::gl_function_table &gl) noexcept {
    return create_clip_from_sources(
        gl, k_vertex_source, std::string_view(k_fragment_source, sizeof(k_fragment_source) - 1),
        nullptr);
}

gltfx_rslt<embedded_program>
create_clip_frame_program(const render::gl_function_table &gl) noexcept {
    return create_clip_from_sources(
        gl, k_frame_vertex_source,
        std::string_view(k_frame_fragment_source, sizeof(k_frame_fragment_source) - 1), nullptr);
}

gltfx_rslt<embedded_program> create_clip_frame_program(const render::gl_function_table &gl,
                                                       const clip_block_binding &owner) noexcept {
    return create_clip_from_sources(
        gl, k_frame_vertex_source,
        std::string_view(k_frame_fragment_source, sizeof(k_frame_fragment_source) - 1), &owner);
}

gltfx_rslt<embedded_program> create_frame_program(const render::gl_function_table &gl) noexcept {
    return create_from_sources(gl, k_frame_vertex_source, k_frame_fragment_source);
}

std::int32_t stencil_discard_of(stencil_pass pass) noexcept {
    if (pass == stencil_pass::mark_shadow) {
        return k_stencil_discard_transparent;
    }
    if (pass == stencil_pass::release_marks) {
        return k_stencil_discard_not_opaque;
    }
    return k_stencil_discard_none;
}

void destroy_embedded_program(const render::gl_function_table &gl,
                              embedded_program &program) noexcept {
    destroy_clip_block_binding(gl, program.clip_block);
    if (program.program != 0) {
        gl.glDeleteProgram(program.program);
    }
    program = embedded_program{};
}

} // namespace glintfx::draw2d
