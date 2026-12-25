// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/nine_patch.hpp>

#include "draw2d/texture_extent.hpp"

// draw2d/nine_patch_check.hpp - N4 of R2D-NINEPATCH: the PURE check of one nine-patch draw call.
// It knows nothing of GL, of the renderer or of the transform. The caller passes the facts of the
// texture that it already has (who owns it, and its size); the check asks them in their place.
//
// ONE REASON PER CALL, the first of these in this order (docs/auditoria-api-nine-patch.md, 2.2):
//   1. not_a_number: a NaN in the rectangle, the source region, the tint, a cut or a width;
//   2. infinite: an infinity in any of them;
//   3. negative_size: a negative width or height of the rectangle or of the region, or a negative
//      cut or width (minus zero is zero, not below it; a negative corner is drawn, not refused);
//   4. unknown_option: the mirror or either repeat mode outside its enumeration;
//   5. texture_not_open and 6. texture_other_renderer: the owner's reason, which the caller got
//      from refusal_of_texture_owner() and passes as it is;
//   7. region_out_of_range: the source region reaches outside the texture
//      (refusal_of_region_range());
//   8. too_many_vertices: the frame has more than 65536 tiles (nine_patch_frame_tile_count(),
//      saturated at 65537, so the check sees the excess), counting each corner, each stretched
//      part and each repetition of a tiled part (Q-N3).
// The pixel range (9) and the crossed pairs of the draw call are the business of the renderer.
namespace glintfx::draw2d {

// The facts of one call, grouped so the check takes one parameter.
struct nine_patch_call {
    glintfx::gltfx_nine_patch_paint paint{};
    glintfx::gltfx_rect_world rect{};
    // none, texture_not_open or texture_other_renderer: refusal_of_texture_owner() of the texture.
    glintfx::gltfx_draw_2d_refusal owner = glintfx::gltfx_draw_2d_refusal::none;
    texture_extent extent{};
};

// The largest number of tiles a frame may draw (Q-N3). One more is refused.
inline constexpr std::uint64_t nine_patch_tile_cap = 65536;

[[nodiscard]] glintfx::gltfx_draw_2d_refusal
refusal_of_nine_patch_call(const nine_patch_call &call) noexcept;

} // namespace glintfx::draw2d
