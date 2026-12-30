// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include <glintfx/core/err.hpp>

#include "draw2d/vertex_stream.hpp"
#include "gl_functions.hpp"

// draw2d/clip_chain_upload.hpp - R2D-CLIP-SHAPE, F3 item (1): the upload of one segment's payload
// (clip_chain_segment.hpp) to the uniform buffer of the clip block. It is ONE upload per segment,
// and it goes through the same send_to_buffer() of the vertex stream (buffer_upload.hpp): no second
// upload path. An empty payload (a segment with no shaped chain) sends nothing. Internal, not
// frozen ABI.

namespace glintfx::draw2d {

inline constexpr std::string_view k_reject_clip_upload = "clip_upload";

// The uniform buffer of the clip block and the size the GL store holds for it (0 when unknown: the
// next upload specifies the store again). Owned by the caller.
struct clip_upload_target {
    render::GLuint buffer = 0;
    std::size_t capacity = 0;
};

// Sends `payload` to `target.buffer` (GL_UNIFORM_BUFFER). A failure forgets the capacity.
[[nodiscard]] gltfx_rslt<void> upload_clip_payload(const render::gl_function_table &gl,
                                                   clip_upload_target &target,
                                                   vertex_upload_technique technique,
                                                   std::span<const std::byte> payload) noexcept;

} // namespace glintfx::draw2d
