// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_chain_upload.hpp"

#include "draw2d/buffer_upload.hpp"
#include "draw2d/prior_gl_errors.hpp"

// draw2d/clip_chain_upload.cpp - R2D-CLIP-SHAPE, F3 item (1): the segment payload goes to the clip
// block's uniform buffer through upload_one_buffer() of buffer_upload.hpp, the path of the vertex
// stream. An empty payload sends nothing.
namespace glintfx::draw2d {

namespace {

constexpr render::GLenum k_gl_uniform_buffer = 0x8A11; // GL_UNIFORM_BUFFER

} // namespace

gltfx_rslt<void> upload_clip_payload(const render::gl_function_table &gl,
                                     clip_upload_target &target, vertex_upload_technique technique,
                                     std::span<const std::byte> payload) noexcept {
    if (payload.empty()) {
        return gltfx_rslt<void>::ok(); // a frame with no shape makes no GL call (zero new calls)
    }
    // The errors another consumer left are drained and said first, so they are not blamed on this
    // upload (the rule of upload_batch, vertex_stream.cpp).
    drain_prior_gl_errors(gl);
    return upload_one_buffer(gl,
                             buffer_upload{k_gl_uniform_buffer, target.buffer, target.capacity,
                                           payload.data(), payload.size()},
                             technique, k_reject_clip_upload);
}

} // namespace glintfx::draw2d
