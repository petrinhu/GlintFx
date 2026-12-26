// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <string_view>

#include <glintfx/core/err.hpp>

#include "draw2d/clip_block_binding.hpp"
#include "draw2d/shadow_group.hpp"
#include "gl_abi.hpp"
#include "gl_functions.hpp"

// draw2d/embedded_program.hpp - R2D-BATCH, fatia B3b (docs/plano-w7d.md sec. 4.3, D-W7D-15,
// docs/auditoria-api-draw2d.md B0 R7/R9, PLANO-errata.md D-API-10): the ONE drawing program the
// renderer embeds, written in GLSL 330 core (the only GL this library targets, GODS_LAWS.md GL-31),
// and the function that compiles and links it through an ALREADY LOADED gl_function_table.
//
// It takes the table, never a context: this file includes nothing of the operating system or of
// src/platform/ (GODS_LAWS.md GL-19), so it compiles and runs on all five systems and can be
// exercised against a table of fakes. The caller (the renderer, B4) makes the context current and
// loads the table through the context's own resolver first.
//
// THE PROGRAM draws the batch of triangle_batch.hpp: position float2 in PIXELS (attribute 0),
// texture coordinate float2 stored times q (attribute 1), color float4 linear and PREMULTIPLIED
// (attribute 2), and the homogeneous coordinate q float (attribute 3, T4a), which the vertex shader
// hands to the fragment stage with the texture coordinate as one vec3 (u q, v q, q). The vertex
// shader turns pixels into clip space with the one uniform `u_viewport_pixels` (top-left origin,
// y down, as the corner roles of core/quad.hpp). The fragment shader multiplies the color by the
// texel of `u_texture` (texture unit 0), read projectively, when `u_textured` is 1 (a textured run,
// T4b-B1, D-W8-469), and by the alpha of that texel alone when it is 2 (a silhouette, H3b-3); 3 and
// 4 are the same two for a texture sampled as pixel art (R2D-TEXTURE-FILTER-PIXELART, D-WP1-0263),
// read with the seam of one screen pixel at each texel edge; an untextured run (0) reads no
// texture. Then it writes the color as it is when the surface encodes for us (the premultiplication
// already happened, once, on the CPU), and encodes it to sRGB itself when `u_encode_srgb` is 1 (the
// context option `srgb_framebuffer` off). The integer `u_stencil_discard` (R2D-SPRITE-SHADE H3a)
// says which fragments a stencil pass of shadow_group.hpp discards: 0 none, the value of every pass
// that does not use the stencil; 1 the TRANSPARENT ones, alpha below half an 8-bit level (0.5 /
// 255), so a shadow marks only where it darkens; 2 the ones NOT OPAQUE, alpha below 1 - 0.5 / 255,
// so a piece releases a mark only where it is opaque. The decision is on the color AFTER the texel,
// before the sRGB encoding.
//
// FAILURE (docs/api-conventions.md R1, R3, R7): a gltfx_err `platform_failure` whose
// rejected_value() is one of the three TOKENS below, never a sentence. The driver's own message
// (a sentence, in the driver's language) goes to the log sink (core/log) as the field `driver_log`
// of the event `draw2d_program_rejected` (category "draw2d", severity err: the library's own
// program being refused is why the renderer cannot open). It is read into a buffer of
// k_driver_log_capacity bytes on the STACK and TRUNCATED to it - no allocation, no std::string
// (GODS_LAWS.md GL-22, R3 degrau 1); a longer message is cut, never refused, and the cut is SAID:
// the event carries a second field, the boolean `driver_log_truncated`, true when the message did
// not fit (the driver's own GL_INFO_LOG_LENGTH, which counts the terminator, is larger than the
// buffer); a third field, `reason`, is a TOKEN that says why (shader_compile_failed,
// program_link_failed, create_shader_returned_zero, create_program_returned_zero), with driver_log
// EMPTY when the refusal was not the driver's own message. Every GL object created on the way is
// deleted before the function returns, on success and on failure.
namespace glintfx::draw2d {

inline constexpr std::string_view k_reject_vertex_shader = "vertex_shader";
inline constexpr std::string_view k_reject_fragment_shader = "fragment_shader";
inline constexpr std::string_view k_reject_program_link = "program_link";

inline constexpr std::string_view k_program_rejected_event = "draw2d_program_rejected";
inline constexpr std::string_view k_driver_log_field = "driver_log";
inline constexpr std::string_view k_driver_log_truncated_field = "driver_log_truncated";
// The third field of the event: WHY the program was refused, as a token (never a sentence of ours,
// R7). driver_log stays EMPTY when the refusal was not the driver's own message.
inline constexpr std::string_view k_reason_field = "reason";
inline constexpr std::string_view k_reason_shader_compile_failed = "shader_compile_failed";
inline constexpr std::string_view k_reason_program_link_failed = "program_link_failed";
inline constexpr std::string_view k_reason_create_shader_returned_zero =
    "create_shader_returned_zero";
inline constexpr std::string_view k_reason_create_program_returned_zero =
    "create_program_returned_zero";
inline constexpr std::size_t k_driver_log_capacity = 1024;

// The attribute locations the shaders declare (the vertex array of B3c/B4 binds to these).
inline constexpr std::uint32_t k_attribute_position = 0;
inline constexpr std::uint32_t k_attribute_texcoord = 1;
inline constexpr std::uint32_t k_attribute_color = 2;
inline constexpr std::uint32_t k_attribute_texcoord_q = 3;
// The frame program only (N5a): the limits of the texture read of each tile, the fifth attribute.
inline constexpr std::uint32_t k_attribute_frame_limits = 4;

// The values of `u_stencil_discard` (see above).
inline constexpr std::int32_t k_stencil_discard_none = 0;
inline constexpr std::int32_t k_stencil_discard_transparent = 1;
inline constexpr std::int32_t k_stencil_discard_not_opaque = 2;

// The `u_stencil_discard` of one pass of shadow_group.hpp.
[[nodiscard]] std::int32_t stencil_discard_of(stencil_pass pass) noexcept;

// The two sources, exposed so a test can check them and a sabotaged copy can be built outside the
// tree; the compile function reads exactly these.
[[nodiscard]] std::string_view embedded_vertex_shader_source() noexcept;
[[nodiscard]] std::string_view embedded_fragment_shader_source() noexcept;

struct embedded_program {
    std::uint32_t program = 0;
    std::int32_t viewport_location = -1;        // uniform vec2 u_viewport_pixels
    std::int32_t encode_srgb_location = -1;     // uniform int u_encode_srgb
    std::int32_t textured_location = -1;        // uniform int u_textured (T4b-B1)
    std::int32_t texture_location = -1;         // uniform sampler2D u_texture (T4b-B1)
    std::int32_t stencil_discard_location = -1; // uniform int u_stencil_discard (H3a)
    clip_block_binding clip_block{};            // R2D-CLIP-SHAPE F3b3: set by the clip variant only
};

// The CLIP variant of the common program (R2D-CLIP-SHAPE F3b3): the same program, with the clip
// coverage of the chain multiplied in before the stencil discard, and the clip block bound. The
// binding and its buffer belong to the program and are deleted with it. A refusal leaves no object.
[[nodiscard]] glintfx::gltfx_rslt<embedded_program>
create_clip_program(const render::gl_function_table &gl) noexcept;

// The clip variant of the FRAME program (R2D-CLIP-SHAPE F3): the frame program with the same clip
// coverage, multiplied in after the derivatives and the texture read and before the stencil
// discard, with the clip block bound. Same ownership and refusal rules as create_clip_program.
[[nodiscard]] glintfx::gltfx_rslt<embedded_program>
create_clip_frame_program(const render::gl_function_table &gl) noexcept;

// The clip frame program of a renderer that already owns a clip block (R2D-CLIP-SHAPE F3): it
// binds the block index to point 0 and creates NO buffer. Its clip_block.buffer stays 0, so the
// program deletes nothing; `owner` (the clip program's binding) owns the buffer and must outlive
// this program. A refusal leaves no object.
[[nodiscard]] glintfx::gltfx_rslt<embedded_program>
create_clip_frame_program(const render::gl_function_table &gl,
                          const clip_block_binding &owner) noexcept;

// Compiles both shaders and links the program. On success the shaders are already deleted and
// `program` is a linked GL program; on failure nothing is left alive.
[[nodiscard]] glintfx::gltfx_rslt<embedded_program>
create_embedded_program(const render::gl_function_table &gl) noexcept;

// The FRAME program (N5a): the variant that draws the tiles of a nine-patch frame. The same
// attributes and uniforms as the program above, plus the fifth attribute (the limits of the read,
// passed flat to the fragment): the fragment divides by q, takes the derivatives BEFORE it clamps
// the coordinate to the limits, and reads with textureGrad. A pixel-art frame takes its snapped
// coordinate (the pixel_art_texel formula) BEFORE the clamp. The common program's sources are not
// touched by this (N5a, A6).
[[nodiscard]] glintfx::gltfx_rslt<embedded_program>
create_frame_program(const render::gl_function_table &gl) noexcept;

// The two frame sources, exposed like the common ones, for the tests.
[[nodiscard]] std::string_view frame_vertex_shader_source() noexcept;
[[nodiscard]] std::string_view frame_fragment_shader_source() noexcept;

// Deletes the program (harmless on an empty one) and empties `program`.
void destroy_embedded_program(const render::gl_function_table &gl,
                              embedded_program &program) noexcept;

} // namespace glintfx::draw2d
