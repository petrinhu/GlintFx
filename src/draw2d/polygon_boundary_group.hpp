// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "draw2d/polygon_boundary_state.hpp"

// draw2d/polygon_boundary_group.hpp - R2D-FILL-POLYGON, P5b (D-WP1-0207). One step of the boundary
// sweep: the point of the least pending event, with every event at that point. The pieces that end
// there leave the status tree; the winding just above the nearest piece below the point is the
// start value; the pieces that start there are placed in dir_less_right order, and each takes the
// winding below it from the one below. Pure: no operating system.
namespace glintfx::draw2d {

// Processes the events of the least point. Requires a non-empty queue. Returns ok, out_of_memory,
// or fault (an internal order fault of the status tree).
[[nodiscard]] boundary_status process_next_point(boundary_state &state) noexcept;

} // namespace glintfx::draw2d
