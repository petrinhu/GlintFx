// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "draw2d/sweep_event_queue.hpp"
#include "draw2d/sweep_side.hpp"

// draw2d/sweep_wave_order.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E2 and E3). The place
// of an event on the sweep line, and the queue order of events. A start event sits at the left end
// of its segment, a finish event at the right end, and a crossing event at the exact crossing of
// its pair (never at the rounded point). Every comparison is exact (crossing_order), so two events
// with sign 0 are the same point. Pure: no allocation, no operating system.
namespace glintfx::draw2d {

// The point where an event happens: a stored point, or the exact crossing of two segments.
[[nodiscard]] sweep_point event_point(sweep_side_view view, const sweep_event &event) noexcept;

// Sign of x minus y in point_before order, both points exact. Zero means the same point.
[[nodiscard]] int compare_sweep_points(sweep_side_view view, const sweep_point &x,
                                       const sweep_point &y) noexcept;

// The queue order (E3): the point first, then finish before crossing before start, then a, then b.
// `context` is a `const sweep_side_view *`. A strict weak order.
[[nodiscard]] bool sweep_event_before(const void *context, const sweep_event &x,
                                      const sweep_event &y) noexcept;

} // namespace glintfx::draw2d
