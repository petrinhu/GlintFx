// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_shape_buffer.hpp"

#include <cmath>

// draw2d/clip_shape_buffer.cpp - R2D-CLIP-SHAPE, slice F3a: packs a chain of shapes into the block.
// Each shape is validated, fitted (CSS) and reduced to the surface (clip_shape.hpp) before it is
// written, so a refusal of any of them refuses the whole chain. No GL, no allocation.
namespace glintfx::draw2d {

namespace {

// The centre, half size, turn, edge and the four radii of a fitted, reduced shape, in the block's
// float layout. The turn is the one of clip_shape.hpp: its cosine and sine are stored, not the
// angle.
clip_block_shape pack_shape(const clip_shape &s) noexcept {
    clip_block_shape p{};
    p.centre_x = static_cast<float>(s.x + s.w * 0.5);
    p.centre_y = static_cast<float>(s.y + s.h * 0.5);
    p.half_w = static_cast<float>(s.w * 0.5);
    p.half_h = static_cast<float>(s.h * 0.5);
    p.cos_turn = static_cast<float>(std::cos(s.turn_radians));
    p.sin_turn = static_cast<float>(std::sin(s.turn_radians));
    p.hard = s.edge == clip_shape_edge::hard ? 1.0F : 0.0F;
    p.top_left_rx = static_cast<float>(s.corners.top_left.rx);
    p.top_left_ry = static_cast<float>(s.corners.top_left.ry);
    p.top_right_rx = static_cast<float>(s.corners.top_right.rx);
    p.top_right_ry = static_cast<float>(s.corners.top_right.ry);
    p.bottom_right_rx = static_cast<float>(s.corners.bottom_right.rx);
    p.bottom_right_ry = static_cast<float>(s.corners.bottom_right.ry);
    p.bottom_left_rx = static_cast<float>(s.corners.bottom_left.rx);
    p.bottom_left_ry = static_cast<float>(s.corners.bottom_left.ry);
    return p;
}

struct surface_extent {
    double w = 0.0;
    double h = 0.0;
};

// Writes shape `i` of the chain into out.shapes[i]. False when the shape is refused.
bool pack_one(const clip_shape &shape, surface_extent surface, clip_block &out,
              std::size_t i) noexcept {
    if (!clip_shape_is_valid(shape)) {
        return false;
    }
    clip_shape fitted = clip_shape_fitted(shape);
    if (!clip_shape_reduce_for_surface(fitted, surface.w, surface.h)) {
        return false;
    }
    out.shapes[i] = pack_shape(fitted);
    return true;
}

} // namespace

bool clip_block_fill(std::span<const clip_shape> chain, double surface_w, double surface_h,
                     clip_block &out) noexcept {
    out.count = 0;
    if (chain.size() > k_clip_block_shapes) {
        return false;
    }
    for (std::size_t i = 0; i < chain.size(); ++i) {
        if (!pack_one(chain[i], surface_extent{surface_w, surface_h}, out, i)) {
            return false;
        }
    }
    out.count = static_cast<std::int32_t>(chain.size());
    return true;
}

} // namespace glintfx::draw2d
