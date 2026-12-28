// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/draw2d/frame_2d_report.hpp>

// draw2d/texture_reader_check.hpp - the reasons only the renderer can give about who READS a
// texture in a call: the texture is not open, or it belongs to another renderer, and then, for an
// atlas image, the reason the atlas receipt gave. The checks are pure: the renderer passes its own
// address and the texture it is asked to read, and nothing here reads GL, the frame or the atlas.
//
// THE ORDER IS THE ONE OF draw_atlas_image() AND OF ITS SIBLINGS, and it is written here once: the
// values of the call are asked first by the caller (texture_region_check.hpp), then the texture's
// owner, then the receipt. A texture of another renderer with a stale receipt is refused as
// texture_other_renderer; a null texture with a receipt of another atlas is refused as
// texture_not_open.
namespace glintfx {

struct texture_2d_impl;

namespace draw2d {

// The owner's reasons: texture_not_open for a null texture, texture_other_renderer when its
// access.owner is not `renderer`, and none otherwise.
[[nodiscard]] gltfx_draw_2d_refusal refusal_of_texture_owner(const texture_2d_impl *texture,
                                                             const void *renderer) noexcept;

// The reason of an atlas image's read: the owner's reason when there is one, and otherwise the
// `receipt` the atlas gave (none when the receipt is current).
[[nodiscard]] gltfx_draw_2d_refusal
refusal_of_atlas_reading(const texture_2d_impl *texture, const void *renderer,
                         gltfx_draw_2d_refusal receipt) noexcept;

} // namespace draw2d

} // namespace glintfx
