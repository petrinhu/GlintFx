// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/nine_patch_geometry.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>

// draw2d/nine_patch_geometry.cpp - N2 of R2D-NINEPATCH. The arithmetic of
// nine_patch_geometry.hpp: the shared edges of each axis, the scale of the
// widths that do not fit, and the draw rule. Pure: no allocation, no throw.

namespace glintfx::draw2d {
namespace {

// The four edges of one axis: the low edge, the first inner edge, the second
// inner edge and the high edge. Column (or row) i spans edges i and i + 1.
using axis_edges = std::array<double, 4>;

// The source edges of one axis. A cut counts at most the region size (R-c). The
// two inner lines may cross: then the middle has no extent, and the parts that
// would cover it do not draw.
axis_edges source_edges(double origin, double size, double cut_low, double cut_high) noexcept {
    const double low = std::min(cut_low, size);
    const double high = std::min(cut_high, size);
    return {origin, origin + low, origin + size - high, origin + size};
}

// The largest factor a pair of widths allows on one axis. A pair that adds up
// to zero sets no limit (R-e): the division is not taken.
double axis_limit(double size, double low, double high) noexcept {
    const double sum = low + high;
    return sum > 0.0 ? size / sum : std::numeric_limits<double>::infinity();
}

struct scaled_widths {
    double left;
    double right;
    double top;
    double bottom;
};

// The four widths, multiplied by one factor only when they do not fit (R-e).
scaled_widths fit_widths(const glintfx::gltfx_nine_patch_border_widths &widths,
                         const glintfx::gltfx_rect_world &dest) noexcept {
    const double factor = std::min(axis_limit(dest.size.x, widths.left, widths.right),
                                   axis_limit(dest.size.y, widths.top, widths.bottom));
    if (factor < 1.0) {
        return {widths.left * factor, widths.right * factor, widths.top * factor,
                widths.bottom * factor};
    }
    return {widths.left, widths.right, widths.top, widths.bottom};
}

// The destination edges of one axis. The first inner edge is kept inside the
// box, and the second is not left before the first (R-f): the last edge is
// origin + size, computed once.
axis_edges dest_edges(double origin, double size, double width_low, double width_high) noexcept {
    const double end = origin + size;
    const double first = std::min(origin + width_low, end);
    const double second = std::min(std::max(end - width_high, first), end);
    return {origin, first, second, end};
}

struct frame_axes {
    axis_edges dest_x;
    axis_edges dest_y;
    axis_edges src_u;
    axis_edges src_v;
};

// The part at (row, col). It draws when its source and its box both have width
// and height above zero (R-g); the middle also needs fill_center (R-b).
nine_patch_piece make_piece(const frame_axes &axes, std::size_t row, std::size_t col,
                            bool fill_center) noexcept {
    nine_patch_piece piece;
    piece.dest_x_min = axes.dest_x[col];
    piece.dest_x_max = axes.dest_x[col + 1];
    piece.dest_y_min = axes.dest_y[row];
    piece.dest_y_max = axes.dest_y[row + 1];
    piece.src_u_min = axes.src_u[col];
    piece.src_u_max = axes.src_u[col + 1];
    piece.src_v_min = axes.src_v[row];
    piece.src_v_max = axes.src_v[row + 1];
    const bool has_extent = piece.dest_x_max > piece.dest_x_min &&
                            piece.dest_y_max > piece.dest_y_min &&
                            piece.src_u_max > piece.src_u_min && piece.src_v_max > piece.src_v_min;
    const bool is_middle = row == 1 && col == 1;
    piece.draws = has_extent && (!is_middle || fill_center);
    return piece;
}

} // namespace

std::array<nine_patch_piece, 9> split_nine_patch(const glintfx::gltfx_rect_texel &source,
                                                 const glintfx::gltfx_nine_patch &patch,
                                                 const glintfx::gltfx_rect_world &dest) noexcept {
    const scaled_widths widths = fit_widths(patch.border_widths, dest);
    const frame_axes axes{
        dest_edges(dest.corner.x, dest.size.x, widths.left, widths.right),
        dest_edges(dest.corner.y, dest.size.y, widths.top, widths.bottom),
        source_edges(source.corner.x, source.size.x, patch.slices.left, patch.slices.right),
        source_edges(source.corner.y, source.size.y, patch.slices.top, patch.slices.bottom),
    };
    std::array<nine_patch_piece, 9> parts{};
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t col = 0; col < 3; ++col) {
            parts[row * 3 + col] = make_piece(axes, row, col, patch.fill_center);
        }
    }
    return parts;
}

} // namespace glintfx::draw2d
