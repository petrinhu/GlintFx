// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/draw2d/renderer_2d.hpp>

#include <cassert>

#include <glintfx/draw2d/texture_atlas.hpp>

#include "draw2d/renderer_2d_impl.hpp"
#include "draw2d/texture_atlas_impl.hpp"

// renderer_2d_facade_atlas.cpp - R2D-TEXTURE, fatia T6-B2: the public method that draws the image
// of an atlas receipt, in its own file because it is the one place where the renderer meets an
// atlas: it reads the receipt in the interior of the atlas and hands the frame machine what it
// read, so renderer_2d_impl.hpp never knows what an atlas is. The same moved-from precondition as
// the rest of the facade.
namespace glintfx {

// cppcheck-suppress-begin passedByValue
// reason: gltfx_atlas_paint and gltfx_rect_world are VALUE types (a few numbers each), and the
// public draw_atlas_image() takes them by value as docs/auditoria-api-texture.md fixes, like
// draw_texture().
void gltfx_renderer_2d::draw_atlas_image(const gltfx_texture_atlas &atlas, gltfx_atlas_paint paint,
                                         gltfx_rect_world rect, gltfx_draw_layer layer) noexcept {
    assert(impl != nullptr &&
           "gltfx_renderer_2d::draw_atlas_image() called on a moved-from renderer - the object no "
           "longer owns its drawing state");
    const draw2d::atlas_receipt_read read = draw2d::read_atlas_receipt(atlas.impl, paint.slot);
    const draw2d::atlas_image_call call{
        atlas.atlas_texture.impl,
        gltfx_texture_paint{gltfx_texture_region{read.region, paint.mirror}, paint.tint},
        read.refusal};
    impl->draw_atlas_image(call, rect, layer);
}

void gltfx_renderer_2d::draw_atlas_quad(const gltfx_texture_atlas &atlas, gltfx_atlas_paint paint,
                                        gltfx_quad_world corners, gltfx_draw_layer layer) noexcept {
    assert(impl != nullptr &&
           "gltfx_renderer_2d::draw_atlas_quad() called on a moved-from renderer - the object no "
           "longer owns its drawing state");
    const draw2d::atlas_receipt_read read = draw2d::read_atlas_receipt(atlas.impl, paint.slot);
    const draw2d::atlas_quad_call call{
        atlas.atlas_texture.impl,
        gltfx_texture_paint{gltfx_texture_region{read.region, paint.mirror}, paint.tint},
        read.refusal};
    impl->draw_atlas_quad(call, corners, layer);
}

// The receipt is read at the call, as draw_atlas_quad() reads it; the frame machine gets the region
// of the image, read here and not kept (docs/auditoria-api-nine-patch.md, section 2.3).
void gltfx_renderer_2d::draw_atlas_nine_patch(const gltfx_texture_atlas &atlas,
                                              gltfx_atlas_nine_patch_paint paint,
                                              gltfx_rect_world rect,
                                              gltfx_draw_layer layer) noexcept {
    assert(
        impl != nullptr &&
        "gltfx_renderer_2d::draw_atlas_nine_patch() called on a moved-from renderer - the object "
        "no longer owns its drawing state");
    const draw2d::atlas_receipt_read read = draw2d::read_atlas_receipt(atlas.impl, paint.slot);
    const draw2d::atlas_nine_patch_call call{
        atlas.atlas_texture.impl,
        gltfx_nine_patch_paint{gltfx_texture_region{read.region, paint.mirror}, paint.patch,
                               paint.tint},
        read.refusal};
    impl->draw_atlas_nine_patch(call, rect, layer);
}
// The receipt is read at the call, as draw_atlas_quad() reads it; the vertices and indices go on
// to the drawing side, read only during the call (docs/api-conventions.md R11).
void gltfx_renderer_2d::fill_atlas_triangles(const gltfx_texture_atlas &atlas,
                                             gltfx_atlas_triangles atlas_triangles,
                                             gltfx_draw_layer layer) noexcept {
    assert(impl != nullptr &&
           "gltfx_renderer_2d::fill_atlas_triangles() called on a moved-from renderer - the object "
           "no longer owns its drawing state");
    const draw2d::atlas_receipt_read read =
        draw2d::read_atlas_receipt(atlas.impl, atlas_triangles.slot);
    const draw2d::atlas_triangles_call call{atlas.atlas_texture.impl, read.refusal, read.region,
                                            atlas_triangles.vertices, {},           false};
    impl->draw_atlas_triangles(call, layer);
}

void gltfx_renderer_2d::fill_indexed_atlas_triangles(const gltfx_texture_atlas &atlas,
                                                     gltfx_atlas_triangles atlas_triangles,
                                                     std::span<const std::uint32_t> indices,
                                                     gltfx_draw_layer layer) noexcept {
    assert(
        impl != nullptr &&
        "gltfx_renderer_2d::fill_indexed_atlas_triangles() called on a moved-from renderer - the "
        "object no longer owns its drawing state");
    const draw2d::atlas_receipt_read read =
        draw2d::read_atlas_receipt(atlas.impl, atlas_triangles.slot);
    const draw2d::atlas_triangles_call call{atlas.atlas_texture.impl, read.refusal, read.region,
                                            atlas_triangles.vertices, indices,      true};
    impl->draw_atlas_triangles(call, layer);
}
// cppcheck-suppress-end passedByValue

} // namespace glintfx
