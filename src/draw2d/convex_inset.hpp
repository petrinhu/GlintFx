// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <span>

#include "draw2d/quad_vertices.hpp"

// draw2d/convex_inset.hpp - R2D-EDGE-SMOOTHING, fatia E1: the inset of ONE closed convex outline
// on the SCREEN, in pixels, in double precision (auditoria-api-edge-smoothing.md, §2.2 and §2.3).
// Pure: no GL, no window, allocates nothing; the caller gives the storage.
//
// THE INSET at distance d is the intersection of the half planes `n_i . p <= c_i - d` of every
// edge i, where n_i is the outward unit normal and c_i the line of the edge. It is convex and it
// never turns inside out, so an edge whose recessed line does not reach the region simply drops
// out of it (the short edge of a clipped square).
namespace glintfx::draw2d {

// The inset of `outline` (closed, convex, in either order) at `distance`. Writes its vertices into
// `out` and returns how many it wrote. Writes nothing and returns 0 when the region has no area
// (empty, a point, a segment), when the outline has no area, when `out` is smaller than the
// number of vertices of `outline`, or when the outline has more than 1024 vertices (the per-edge
// data are kept on the stack, so the outline is never copied and nothing is allocated).
[[nodiscard]] std::size_t write_convex_inset(std::span<const pixel_position_wide> outline,
                                             double distance,
                                             std::span<pixel_position_wide> out) noexcept;

// The inscribed radius of `outline`: the largest distance at which its inset still has area. It is
// found by 80 bisections on [0, sqrt(A / pi)], a fixed count, so it returns for every outline (no
// stopping test on a double, parecer-cto.md F1). Returns 0 for an outline of zero area, and also
// for one of more than 1024 vertices, as write_convex_inset does.
[[nodiscard]] double convex_inscribed_radius(std::span<const pixel_position_wide> outline) noexcept;

} // namespace glintfx::draw2d
