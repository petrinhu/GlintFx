// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>

#include "draw2d/pod_buffer.hpp"

// draw2d/polygon_edges.hpp - R2D-FILL-POLYGON, P3 (D-WP1-0225: the positions are the single
// precision pixel positions the batch transform gives; this module only sees their values, as
// doubles that hold floats exactly). Two atoms: the edges of the outlines of one polygon, and the
// total order in which the sweep meets them. Pure: no GL, no window, no operating system.
//
// An edge runs from one point of an outline to the next, the last one closing to the first. An
// edge of zero length (two equal points in a row, or a closing edge of one point) covers nothing
// and is dropped. Signed zero is written as +0.0 in every edge, so that equal points are equal in
// every bit that the order reads.
namespace glintfx::draw2d {

struct polygon_edge {
    glintfx::gltfx_vec2_world from;
    glintfx::gltfx_vec2_world to;
};

// Appends the edges of every outline of the call, in outline order, to `edges`. An empty
// contour_ends means one outline of all the points. False when the allocator refused: `edges`
// then holds whatever was appended before, and the caller degrades (R3).
[[nodiscard]] bool build_polygon_edges(const batch_allocator &allocator,
                                       std::span<const glintfx::gltfx_vec2_world> points,
                                       std::span<const std::uint32_t> contour_ends,
                                       pod_buffer<polygon_edge> &edges) noexcept;

// The sweep's total order on points: by x, then by y. Equal points are neither before the other.
[[nodiscard]] bool point_before(glintfx::gltfx_vec2_world p, glintfx::gltfx_vec2_world q) noexcept;

// The sweep's total order on edges: by left point, then by right point, then by direction. Two
// edges are equal only when they are the same edge in the same direction, so the sorted list does
// not depend on the order in which the outlines were given.
[[nodiscard]] bool edge_before(const polygon_edge &e, const polygon_edge &f) noexcept;

// Sorts `edges` by edge_before, in place (no allocation).
void sort_polygon_edges(pod_buffer<polygon_edge> &edges) noexcept;

} // namespace glintfx::draw2d
