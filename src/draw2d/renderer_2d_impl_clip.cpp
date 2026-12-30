// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cmath>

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

namespace {

// The reason a shape is refused, in the order the public text names them: a NaN first, then an
// infinity, then a negative size or radius. Called only for a shape clip_shape_is_valid() refused.
draw2d::clip_refusal refusal_of_clip_shape(const draw2d::clip_shape &shape) noexcept {
    const std::array<double, 13> values = {
        shape.x,
        shape.y,
        shape.w,
        shape.h,
        shape.turn_radians,
        shape.corners.top_left.rx,
        shape.corners.top_left.ry,
        shape.corners.top_right.rx,
        shape.corners.top_right.ry,
        shape.corners.bottom_right.rx,
        shape.corners.bottom_right.ry,
        shape.corners.bottom_left.rx,
        shape.corners.bottom_left.ry,
    };
    for (const double value : values) {
        if (std::isnan(value)) {
            return draw2d::clip_refusal::not_a_number;
        }
    }
    for (const double value : values) {
        if (std::isinf(value)) {
            return draw2d::clip_refusal::infinite;
        }
    }
    return draw2d::clip_refusal::negative_size;
}

} // namespace

void renderer_2d_impl::push_clip_shape(const draw2d::clip_shape &shape) noexcept {
    if (!frame_open) {
        tally.clip_call_outside_frame();
        return;
    }
    if (!draw2d::clip_shape_is_valid(shape)) {
        clips.push_shape(draw2d::clip_shape{}, draw2d::clip_shape_extent{},
                         refusal_of_clip_shape(shape));
        return;
    }
    const draw2d::clip_shape fitted = draw2d::clip_shape_fitted(shape);
    // A shape with no area, or a surface with none, clips everything: the empty rectangle.
    if (fitted.w == 0.0 || fitted.h == 0.0 || surface_width == 0 || surface_height == 0) {
        clips.push(gltfx_rect_screen{});
        return;
    }
    // The card gets the shape reduced to the surface (clip_shape_buffer.cpp). One that cannot be
    // reduced is refused here, so the report says so (leader, 25/12/2026).
    draw2d::clip_shape reduced = fitted;
    if (!draw2d::clip_shape_reduce_for_surface(reduced, surface_width, surface_height)) {
        clips.push_shape(draw2d::clip_shape{}, draw2d::clip_shape_extent{},
                         draw2d::clip_refusal::unreducible);
        return;
    }
    clips.push_shape(fitted, draw2d::clip_shape_bounds(fitted), draw2d::clip_refusal::none);
}

void renderer_2d_impl::pop_clip() noexcept {
    if (frame_open) {
        clips.pop();
    } else {
        tally.clip_call_outside_frame();
    }
}

} // namespace glintfx
