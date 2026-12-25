// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstdint>

#include <glintfx/draw2d/nine_patch.hpp>

#include "draw2d/nine_patch_geometry.hpp"

// draw2d/nine_patch_tiles.hpp - N3 of R2D-NINEPATCH: the tiles of a nine-patch frame, one axis at a
// time. The rules are the approved text of nine_patch.hpp (THE LENGTH OF A TILE, NO CRACK BETWEEN
// PARTS, and the comment of each mode). No GL, no memory, no exception: the tile is computed by
// index, so a count of 65536 tiles needs no array. Internal, not frozen ABI.
//
// THE COUNT SATURATES. The count is never more than nine_patch_tile_count_saturation (one more than
// the cap that the N4 refuses), so a product of two counts, or a sum of nine, fits in 64 bits.
//
// A tile is meaningful only for an index below the count; the caller (N4) refuses frames above the
// cap before it asks for tiles.

namespace glintfx::draw2d {

inline constexpr std::uint64_t nine_patch_tile_count_saturation = 65537;

// One axis of a part: its box in the destination, its range in the source (texels), the length of
// one tile in world units and the mode that repeats it.
struct nine_patch_axis {
    double dest_min = 0.0;
    double dest_max = 0.0;
    double src_min = 0.0;
    double src_max = 0.0;
    double tile_length = 0.0;
    glintfx::gltfx_nine_patch_repeat mode = glintfx::gltfx_nine_patch_repeat::stretch;
};

// One tile: its box in the destination and its range in the source.
struct nine_patch_tile {
    double dest_min = 0.0;
    double dest_max = 0.0;
    double src_min = 0.0;
    double src_max = 0.0;
};

// The length of one tile along each axis of a part, in world units (R-5). A corner has none: it is
// one tile, and so is a stretched edge's thickness.
struct nine_patch_part_tiles {
    double x = 0.0;
    double y = 0.0;
};

[[nodiscard]] std::uint64_t nine_patch_axis_tile_count(const nine_patch_axis &axis) noexcept;

[[nodiscard]] nine_patch_tile nine_patch_axis_tile(const nine_patch_axis &axis,
                                                   std::uint64_t index) noexcept;

[[nodiscard]] std::array<nine_patch_part_tiles, 9>
nine_patch_tile_lengths(const std::array<nine_patch_piece, 9> &parts) noexcept;

[[nodiscard]] std::uint64_t
nine_patch_frame_tile_count(const std::array<nine_patch_piece, 9> &parts,
                            const glintfx::gltfx_nine_patch &patch) noexcept;

} // namespace glintfx::draw2d
