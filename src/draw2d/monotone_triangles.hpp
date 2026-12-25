// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_monotone.hpp"

// draw2d/monotone_triangles.hpp - R2D-FILL-POLYGON, P6 (Emenda 18). The triangulation of every
// region of a monotone set, by the linear stack of de Berg et al. (3.3). The output indexes the
// points of the set: no point is made. Pure: no operating system.
namespace glintfx::draw2d {

// The parts of the cost (Emenda 18, section 4): the exact predicates, the pushes and the pops.
struct triangle_report {
    std::uint64_t cost = 0;            // predicate_calls + stack_pushes + stack_pops
    std::uint64_t predicate_calls = 0; // exact predicates of the inside tests and the orientations
    std::uint64_t stack_pushes = 0;    // every push of the stack
    std::uint64_t stack_pops = 0;      // every pop of the stack
    std::uint64_t triangles = 0;       // triangles written
};

// Writes 3 indexes into set.monotone_points per triangle, counterclockwise, region by region. On ok
// the caller releases the buffer with release_region_triangles. Any other status leaves it empty.
[[nodiscard]] boundary_status triangulate_monotone(const batch_allocator &allocator,
                                                   const monotone_set &set,
                                                   pod_buffer<std::uint32_t> &region_triangles,
                                                   triangle_report &report) noexcept;

// Gives the block back and leaves the buffer empty.
void release_region_triangles(const batch_allocator &allocator,
                              pod_buffer<std::uint32_t> &region_triangles) noexcept;

} // namespace glintfx::draw2d
