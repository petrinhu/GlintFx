// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/nine_patch.hpp>

// draw2d/nine_patch_geometry.hpp - N2 of R2D-NINEPATCH
// (docs/auditoria-api-nine-patch.md, P-01, P-04 and P-06). The pure geometry of
// the frame: from the region of the source and the four cuts, and from the
// rectangle of the destination and the four widths, the nine parts, each with
// its two edges on x and on y in the destination, its two edges on u and on v
// in the source (absolute texels), and whether it draws. No GL, no memory, no
// allocator. NOT under include/glintfx/: internal, not frozen ABI.
//
// THE SHARED EDGES. Each boundary between neighbouring parts is computed once
// and both parts read the same value, so a column shares its two x edges and a
// row shares its two y edges, bit for bit.
//
// THE WIDTHS DO NOT FIT. When the widths of an axis pair do not fit the
// rectangle, all four are multiplied by one factor, the smallest of the two
// axes, and only when that factor is below 1. A pair that adds up to zero sets
// no limit.
//
// A PART DRAWS when its source and its box both have width and height above
// zero, and the middle also needs fill_center. A cut that reaches the region
// size counts as the region size.

namespace glintfx::draw2d {

// The nine parts, in row-major order: the row is top, middle, bottom and the
// column is left, middle, right.
enum class nine_patch_part : std::uint8_t {
    top_left,
    top,
    top_right,
    left,
    middle,
    right,
    bottom_left,
    bottom,
    bottom_right,
};

// One part: its box in the destination (min and max on x and on y), its range
// in the source (min and max on u and on v, absolute texels), and whether it
// draws.
struct nine_patch_piece {
    double dest_x_min = 0.0;
    double dest_x_max = 0.0;
    double dest_y_min = 0.0;
    double dest_y_max = 0.0;
    double src_u_min = 0.0;
    double src_u_max = 0.0;
    double src_v_min = 0.0;
    double src_v_max = 0.0;
    bool draws = false;
};

// The nine parts of a frame, indexed by nine_patch_part. Never throws and never
// allocates.
[[nodiscard]] std::array<nine_patch_piece, 9>
split_nine_patch(const glintfx::gltfx_rect_texel &source, const glintfx::gltfx_nine_patch &patch,
                 const glintfx::gltfx_rect_world &dest) noexcept;

} // namespace glintfx::draw2d
