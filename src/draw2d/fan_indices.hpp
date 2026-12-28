// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

// draw2d/fan_indices.hpp - R2D-SHAPES, W9-B STROKE-FAN-ATOM: the indices of the two fans of the
// draw2d, in one place, so that the two of them keep one name each. Pure: no GL, no window,
// allocates nothing.
//
// THE POLYGON FAN: vertex 0 is the first point of a convex polygon, and triangle t is (0, t + 1,
// t + 2). A polygon of n points gives n - 2 triangles, 3 (n - 2) indices; under three points, none.
//
// THE RIM FAN (D-W8-272): vertex 0 is the centre and vertices 1 to n go once around the rim;
// triangle k is (0, k + 1, k + 2), the last one closing on vertex 1. n triangles, 3 n indices. A
// filled ellipse, and an outline whose hole is empty, are rim fans.
namespace glintfx::draw2d {

// The largest vertex count whose indices still fit a 32-bit index.
inline constexpr std::size_t k_largest_index_vertex_count =
    static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max());

// The indices of the fan of a convex polygon of `point_count` points: 3 (point_count - 2), or none
// below three points.
[[nodiscard]] std::size_t polygon_fan_index_count(std::size_t point_count) noexcept;

// Writes the fan (0, 1, 2), (0, 2, 3), ... into all of `indices`, whose size is a
// polygon_fan_index_count().
void write_polygon_fan_indices(std::span<std::uint32_t> indices) noexcept;

// Writes the rim fan of `rim_count` points into `out` and answers the count written, 3 rim_count;
// 0, writing nothing, when rim_count is 0, when the vertices would not fit a 32-bit index, or when
// `out` holds fewer.
[[nodiscard]] std::size_t write_rim_fan_indices(std::size_t rim_count,
                                                std::span<std::uint32_t> out) noexcept;

} // namespace glintfx::draw2d
