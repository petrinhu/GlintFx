// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/draw2d/renderer_2d.hpp>

#include <cassert>

#include "draw2d/renderer_2d_impl.hpp"
#include "draw2d/texture_2d_impl.hpp"

// renderer_2d_facade_nine_patch.cpp - R2D-NINEPATCH, fatia N5b-1: the public draw_nine_patch()
// method. It keeps the precondition the public header states for every method (a moved-from
// renderer is not used) and forwards the call to the interior in one line; the refusals are the
// interior's (renderer_2d_impl_nine_patch.cpp).

namespace glintfx {

// cppcheck-suppress-begin passedByValue
// reason: gltfx_rect_world is a VALUE type (a few numbers), and gltfx_nine_patch_paint is a
// trivially copyable group of 128 bytes (region, frame and tint); the public draw_nine_patch()
// takes both by value as docs/auditoria-api-nine-patch.md:277 fixes, like draw_texture().
void gltfx_renderer_2d::draw_nine_patch(const gltfx_texture_2d &texture,
                                        gltfx_nine_patch_paint paint, gltfx_rect_world rect,
                                        gltfx_draw_layer layer) noexcept {
    assert(impl != nullptr &&
           "gltfx_renderer_2d::draw_nine_patch() called on a moved-from renderer - the object no "
           "longer owns its drawing state");
    impl->draw_nine_patch(texture.impl, paint, rect, layer);
}
// cppcheck-suppress-end passedByValue

} // namespace glintfx
