// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_chain_upload.hpp"

// draw2d/clip_chain_upload.cpp - R2D-CLIP-SHAPE, F3 item (1). Stub: the red of the test comes first
// (GL-20), so this returns without a call and the assertions fail.
namespace glintfx::draw2d {

gltfx_rslt<void> upload_clip_payload(const render::gl_function_table &gl,
                                     clip_upload_target &target, vertex_upload_technique technique,
                                     std::span<const std::byte> payload) noexcept {
    (void)gl;
    (void)target;
    (void)technique;
    (void)payload;
    return gltfx_rslt<void>::ok();
}

} // namespace glintfx::draw2d
