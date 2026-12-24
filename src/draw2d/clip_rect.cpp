// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_rect.hpp"

// RED STUB (GL-20): every function returns a sentinel that no expected value equals, so the test
// fails for the right reason. The implementation replaces this file in the green commit.

namespace glintfx::draw2d {

clip_box empty_clip_box() noexcept { return clip_box{-1, -1, -1, -1}; }

clip_box surface_clip_box(std::int32_t, std::int32_t) noexcept { return clip_box{-1, -1, -1, -1}; }

bool is_empty_clip(const clip_box &) noexcept { return false; }

clip_refusal refuse_rect(const gltfx_rect_screen &) noexcept { return clip_refusal::none; }

std::int32_t pixel_edge_index(double, std::int32_t) noexcept { return -1; }

clip_snap snap_rect_to_pixels(const gltfx_rect_screen &, std::int32_t, std::int32_t) noexcept {
    return clip_snap{clip_box{-1, -1, -1, -1}, clip_refusal::none};
}

clip_box intersect_clip(const clip_box &, const clip_box &) noexcept {
    return clip_box{-1, -1, -1, -1};
}

clip_scissor to_gl_scissor(const clip_box &, std::int32_t) noexcept {
    return clip_scissor{-1, -1, -1, -1};
}

} // namespace glintfx::draw2d
