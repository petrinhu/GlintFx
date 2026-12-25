// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>

#include "draw2d/sweep_side.hpp"

// draw2d/polygon_corner_order.hpp - R2D-FILL-POLYGON, P5c-1 (Emenda 15). The order of the edge ends
// that meet at one point: by point_before on the point, and within one point around it,
// counterclockwise from straight down. It uses only the predicates the sweep already has
// (dir_less_right for the edges that leave the point, dir_less_left for the edges that arrive), and
// no floating-point angle. Pure: no allocation, no operating system.
namespace glintfx::draw2d {

// One end of one filled edge: the point, the index of the edge, and whether the point is its right
// end (the edge arrives at the point) or its left end (the edge leaves it).
struct corner_incidence {
    glintfx::gltfx_vec2_world at;
    std::uint32_t edge;
    bool incoming;
};

// Strict order of two incidences. Different points: point_before. The same point: the sector class
// (0 a vertical edge going down, 1 an edge going right, 2 a vertical edge going up, 3 an edge going
// left), and within a class the sweep's own order.
[[nodiscard]] bool incidence_before(sweep_side_view view, const corner_incidence &a,
                                    const corner_incidence &b) noexcept;

// Sorts the incidences by incidence_before, counting every comparison in `steps`.
void sort_incidences(std::span<corner_incidence> incidences, sweep_side_view view,
                     std::uint64_t &steps) noexcept;

} // namespace glintfx::draw2d
