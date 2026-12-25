// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/nine_patch_tiles.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

// draw2d/nine_patch_tiles.cpp - N3 of R2D-NINEPATCH: the tile of one axis for the four modes, the
// length of the tile of each edge (THE LENGTH OF A TILE) and the count of the frame. Every count is
// taken in double and saturated before it becomes an integer; every tile is computed by index, so
// the edge between two tiles is one value read by both. Pure: no allocation, no throw.

namespace glintfx::draw2d {
namespace {

using glintfx::gltfx_nine_patch_repeat;

constexpr std::size_t kTop = 1;
constexpr std::size_t kLeft = 3;
constexpr std::size_t kMiddle = 4;
constexpr std::size_t kRight = 5;
constexpr std::size_t kBottom = 7;

// The count as an integer. Anything at or above the saturation, NaN included, gives the saturation.
std::uint64_t saturate(double count) noexcept {
    if (!(count < static_cast<double>(nine_patch_tile_count_saturation))) {
        return nine_patch_tile_count_saturation;
    }
    return static_cast<std::uint64_t>(count);
}

// rounded: the length over the tile, rounded to the nearest whole number, a half rounds up, never
// below 1 (R-3). The fraction is taken on the exact remainder, so 2.5 goes to 3.
double rounded_slots(double length, double tile) noexcept {
    const double ratio = length / tile;
    double whole = std::floor(ratio);
    if (ratio - whole >= 0.5) {
        whole += 1.0;
    }
    return std::max(1.0, whole);
}

// space: whole tiles only, and what is left over is shared by the gaps (R-4).
double space_slots(double length, double tile) noexcept { return std::floor(length / tile); }

// repeat: the tiles on each side of the centred one (R-2). A box shorter than one tile has none.
double repeat_extra(double length, double tile) noexcept {
    if (length < tile) {
        return 0.0;
    }
    return std::ceil((length - tile) / (2.0 * tile));
}

double box_length(const nine_patch_axis &axis) noexcept { return axis.dest_max - axis.dest_min; }

double source_length(const nine_patch_axis &axis) noexcept { return axis.src_max - axis.src_min; }

// The edge j of a rounded axis. The first and the last are the box, bit for bit (R-6).
double rounded_edge(const nine_patch_axis &axis, double slots, double step, double j) noexcept {
    if (j >= slots) {
        return axis.dest_max;
    }
    return axis.dest_min + j * step;
}

nine_patch_tile rounded_tile(const nine_patch_axis &axis, double k) noexcept {
    const double length = box_length(axis);
    const double slots = rounded_slots(length, axis.tile_length);
    const double step = length / slots;
    const double lo = k > 0.0 ? rounded_edge(axis, slots, step, k) : axis.dest_min;
    const double hi = rounded_edge(axis, slots, step, k + 1.0);
    return {lo, hi, axis.src_min, axis.src_max};
}

nine_patch_tile space_tile(const nine_patch_axis &axis, double k) noexcept {
    const double length = box_length(axis);
    const double tile = axis.tile_length;
    const double slots = space_slots(length, tile);
    const double gap = std::max(0.0, (length - slots * tile) / (slots + 1.0));
    const double start = axis.dest_min + gap + k * (tile + gap);
    return {start, start + tile, axis.src_min, axis.src_max};
}

// The edge j of a repeated axis, clamped to the box; the first and the last are the box.
double repeat_edge(const nine_patch_axis &axis, double first, double count, double j) noexcept {
    if (j <= 0.0) {
        return axis.dest_min;
    }
    if (j >= count) {
        return axis.dest_max;
    }
    return std::min(std::max(first + j * axis.tile_length, axis.dest_min), axis.dest_max);
}

nine_patch_tile repeat_tile(const nine_patch_axis &axis, double k) noexcept {
    const double length = box_length(axis);
    const double tile = axis.tile_length;
    const double count = 1.0 + 2.0 * repeat_extra(length, tile);
    const double first = axis.dest_min + length / 2.0 - tile / 2.0 - (count - 1.0) / 2.0 * tile;
    const double raw_lo = first + k * tile;
    const double lo = repeat_edge(axis, first, count, k);
    const double hi = repeat_edge(axis, first, count, k + 1.0);
    const double scale = source_length(axis) / tile;
    return {lo, hi, axis.src_min + (lo - raw_lo) * scale, axis.src_min + (hi - raw_lo) * scale};
}

// The factor a thickness got: its box over its cut. A cut or a width of zero gives no factor (R-5).
struct thickness_factor {
    double value;
    bool has;
};

thickness_factor factor_of(double dest_thickness, double src_cut) noexcept {
    if (dest_thickness > 0.0 && src_cut > 0.0) {
        return {dest_thickness / src_cut, true};
    }
    return {0.0, false};
}

double dest_width(const nine_patch_piece &piece) noexcept {
    return piece.dest_x_max - piece.dest_x_min;
}

double dest_height(const nine_patch_piece &piece) noexcept {
    return piece.dest_y_max - piece.dest_y_min;
}

double src_width(const nine_patch_piece &piece) noexcept {
    return piece.src_u_max - piece.src_u_min;
}

double src_height(const nine_patch_piece &piece) noexcept {
    return piece.src_v_max - piece.src_v_min;
}

// The number of tiles of one axis of one part, for a part that repeats along it. A corner, or the
// thickness of an edge, is one tile.
std::uint64_t axis_tiles(const nine_patch_axis &axis) noexcept {
    return nine_patch_axis_tile_count(axis);
}

std::uint64_t part_tiles(const nine_patch_piece &piece, nine_patch_part_tiles lengths,
                         const glintfx::gltfx_nine_patch &patch, std::size_t index) noexcept {
    nine_patch_axis x;
    x.dest_min = piece.dest_x_min;
    x.dest_max = piece.dest_x_max;
    x.src_min = piece.src_u_min;
    x.src_max = piece.src_u_max;
    x.tile_length = lengths.x;
    x.mode = patch.repeat_horizontal;
    nine_patch_axis y;
    y.dest_min = piece.dest_y_min;
    y.dest_max = piece.dest_y_max;
    y.src_min = piece.src_v_min;
    y.src_max = piece.src_v_max;
    y.tile_length = lengths.y;
    y.mode = patch.repeat_vertical;
    const bool repeats_x = index == kTop || index == kBottom || index == kMiddle;
    const bool repeats_y = index == kLeft || index == kRight || index == kMiddle;
    const std::uint64_t across = repeats_x ? axis_tiles(x) : 1;
    const std::uint64_t along = repeats_y ? axis_tiles(y) : 1;
    return across * along;
}

} // namespace

std::uint64_t nine_patch_axis_tile_count(const nine_patch_axis &axis) noexcept {
    const double length = box_length(axis);
    const double tile = axis.tile_length;
    if (!(length > 0.0 && source_length(axis) > 0.0 && tile > 0.0)) {
        return 0;
    }
    if (axis.mode == gltfx_nine_patch_repeat::stretch) {
        return 1;
    }
    if (axis.mode == gltfx_nine_patch_repeat::rounded) {
        return saturate(rounded_slots(length, tile));
    }
    if (axis.mode == gltfx_nine_patch_repeat::space) {
        return saturate(space_slots(length, tile));
    }
    return saturate(1.0 + 2.0 * repeat_extra(length, tile));
}

nine_patch_tile nine_patch_axis_tile(const nine_patch_axis &axis, std::uint64_t index) noexcept {
    if (index >= nine_patch_axis_tile_count(axis)) {
        return {};
    }
    const double k = static_cast<double>(index);
    if (axis.mode == gltfx_nine_patch_repeat::stretch) {
        return {axis.dest_min, axis.dest_max, axis.src_min, axis.src_max};
    }
    if (axis.mode == gltfx_nine_patch_repeat::rounded) {
        return rounded_tile(axis, k);
    }
    if (axis.mode == gltfx_nine_patch_repeat::space) {
        return space_tile(axis, k);
    }
    return repeat_tile(axis, k);
}

std::array<nine_patch_part_tiles, 9>
nine_patch_tile_lengths(const std::array<nine_patch_piece, 9> &parts) noexcept {
    const thickness_factor top = factor_of(dest_height(parts[kTop]), src_height(parts[kTop]));
    const thickness_factor bottom =
        factor_of(dest_height(parts[kBottom]), src_height(parts[kBottom]));
    const thickness_factor left = factor_of(dest_width(parts[kLeft]), src_width(parts[kLeft]));
    const thickness_factor right = factor_of(dest_width(parts[kRight]), src_width(parts[kRight]));
    // The middle takes its horizontal factor from the top edge, then the bottom, then 1 unit per
    // texel; its vertical factor from the left edge, then the right, then 1.
    const double middle_x = top.has ? top.value : (bottom.has ? bottom.value : 1.0);
    const double middle_y = left.has ? left.value : (right.has ? right.value : 1.0);
    std::array<nine_patch_part_tiles, 9> out{};
    out[kTop].x = src_width(parts[kTop]) * top.value;
    out[kBottom].x = src_width(parts[kBottom]) * bottom.value;
    out[kLeft].y = src_height(parts[kLeft]) * left.value;
    out[kRight].y = src_height(parts[kRight]) * right.value;
    out[kMiddle].x = src_width(parts[kMiddle]) * middle_x;
    out[kMiddle].y = src_height(parts[kMiddle]) * middle_y;
    return out;
}

std::uint64_t nine_patch_frame_tile_count(const std::array<nine_patch_piece, 9> &parts,
                                          const glintfx::gltfx_nine_patch &patch) noexcept {
    const std::array<nine_patch_part_tiles, 9> lengths = nine_patch_tile_lengths(parts);
    std::uint64_t total = 0;
    for (std::size_t index = 0; index < parts.size(); ++index) {
        if (!parts[index].draws) {
            continue;
        }
        total += part_tiles(parts[index], lengths[index], patch, index);
    }
    return std::min(total, nine_patch_tile_count_saturation);
}

} // namespace glintfx::draw2d
