// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_shape_buffer.hpp"

// RED STUB (R2D-CLIP-SHAPE F3a, GL-20): declared, not implemented yet. The block tests must fail on
// assertions, not on compilation.
namespace glintfx::draw2d {

bool clip_block_fill(std::span<const clip_shape> chain, double surface_w, double surface_h,
                     clip_block &out) noexcept {
    (void)chain;
    (void)surface_w;
    (void)surface_h;
    out.count = 0;
    return false;
}

} // namespace glintfx::draw2d
