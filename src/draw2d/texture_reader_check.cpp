// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/texture_reader_check.hpp"

#include "draw2d/texture_2d_impl.hpp"

namespace glintfx::draw2d {

gltfx_draw_2d_refusal refusal_of_texture_owner(const texture_2d_impl *texture,
                                               const void *renderer) noexcept {
    if (texture == nullptr) {
        return gltfx_draw_2d_refusal::texture_not_open;
    }
    if (texture->access.owner != renderer) {
        return gltfx_draw_2d_refusal::texture_other_renderer;
    }
    return gltfx_draw_2d_refusal::none;
}

gltfx_draw_2d_refusal refusal_of_atlas_reading(const texture_2d_impl *texture, const void *renderer,
                                               gltfx_draw_2d_refusal receipt) noexcept {
    const gltfx_draw_2d_refusal by_owner = refusal_of_texture_owner(texture, renderer);
    if (by_owner != gltfx_draw_2d_refusal::none) {
        return by_owner;
    }
    return receipt;
}

} // namespace glintfx::draw2d
