// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/renderer_2d_impl.hpp"

// draw2d/renderer_2d_impl_clip.cpp - R2D-CLIP-RECT C3a: the clip methods of the interior, split
// from renderer_2d_impl.cpp as the shadows and the ellipses are (GL-17). A push or a pop moves the
// stack only inside an open frame; the counting of the calls that do not is C3b's
// (frame_report_tally).
namespace glintfx {

void renderer_2d_impl::push_clip(const gltfx_rect_screen &rect) noexcept {
    if (frame_open) {
        clips.push(rect);
    } else {
        tally.clip_call_outside_frame();
    }
}

void renderer_2d_impl::pop_clip() noexcept {
    if (frame_open) {
        clips.pop();
    } else {
        tally.clip_call_outside_frame();
    }
}

} // namespace glintfx
