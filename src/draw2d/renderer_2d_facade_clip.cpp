// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/draw2d/renderer_2d.hpp>

#include <cassert>

#include "draw2d/renderer_2d_impl.hpp"

// renderer_2d_facade_clip.cpp - R2D-CLIP-RECT C3b: the two public clip methods,
// in their own file as the families of the facade are (GL-17, GL-19). Each is a
// forward to the frame machine (renderer_2d_impl_clip.cpp), with the same
// moved-from precondition as the rest of the facade.
namespace glintfx {

namespace {

draw2d::clip_shape_radius radius_of(gltfx_clip_radius r) noexcept {
    return draw2d::clip_shape_radius{.rx = r.x, .ry = r.y};
}

// The public value in the frame machine's double precision, field by field.
draw2d::clip_shape shape_of(const gltfx_clip_shape &s) noexcept {
    const draw2d::clip_shape_corners corners{.top_left = radius_of(s.corners.top_left),
                                             .top_right = radius_of(s.corners.top_right),
                                             .bottom_right = radius_of(s.corners.bottom_right),
                                             .bottom_left = radius_of(s.corners.bottom_left)};
    return draw2d::clip_shape{.x = s.rect.corner.x,
                              .y = s.rect.corner.y,
                              .w = s.rect.size.x,
                              .h = s.rect.size.y,
                              .corners = corners,
                              .turn_radians = s.turn.radians,
                              .edge = s.edge == gltfx_clip_edge::hard
                                          ? draw2d::clip_shape_edge::hard
                                          : draw2d::clip_shape_edge::smooth};
}

} // namespace

// cppcheck-suppress-begin passedByValue
// reason: gltfx_rect_screen is a VALUE type, and push_clip_rect() takes it by
// value as the public text fixes it: the copy is four numbers.
void gltfx_renderer_2d::push_clip_rect(gltfx_rect_screen rect) noexcept {
    assert(impl != nullptr &&
           "gltfx_renderer_2d::push_clip_rect() called on a moved-from renderer - "
           "the object no longer owns its drawing state");
    impl->push_clip(rect);
}
// cppcheck-suppress-end passedByValue

void gltfx_renderer_2d::push_clip_shape(const gltfx_clip_shape &shape) noexcept {
    assert(impl != nullptr &&
           "gltfx_renderer_2d::push_clip_shape() called on a moved-from renderer - "
           "the object no longer owns its drawing state");
    impl->push_clip_shape(shape_of(shape));
}

void gltfx_renderer_2d::pop_clip() noexcept {
    assert(impl != nullptr && "gltfx_renderer_2d::pop_clip() called on a moved-from renderer - "
                              "the object no longer owns its drawing state");
    impl->pop_clip();
}

} // namespace glintfx
