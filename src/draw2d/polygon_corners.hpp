// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"

// draw2d/polygon_corners.hpp - R2D-FILL-POLYGON, P5c-1 (Emenda 15). The painted corners of the
// boundary: around every point the boundary touches, the sectors between its edges, in angular
// order, that are painted. Each painted sector is one corner, written as the edge that enters it
// and the edge that leaves it, so a point of degree four (a pinch, a bowtie crossing) has two
// corners, each with its own pair of edges. Only copies of ends are written; no point is made.
// Pure: no operating system.
namespace glintfx::draw2d {

// One painted corner. `at` is a bit-for-bit end of the edges; edge_in and edge_out index the
// filled_edges the call read. The painted side lies to the left of the walk edge_in -> at ->
// edge_out.
struct filled_corner {
    glintfx::gltfx_vec2_world at;
    std::uint32_t edge_in;
    std::uint32_t edge_out;
};

// The cost of the call: the comparisons of the angular sort and of the sort by point, plus the
// exact predicates of the angular order. The cost is the sum of the two parcels.
struct corner_report {
    std::uint64_t cost = 0;
    std::uint64_t sort_steps = 0;      // measured: comparisons of the incidence sort
    std::uint64_t predicate_calls = 0; // measured: exact predicates of the angular order
    std::uint64_t incidences = 0;      // two per edge: the size of the sort
};

// Writes to `corners` the painted corners, in point_before order of `at`, and within one point in
// the angular order of its sectors. A fault (the two sides of a sector disagree) never reaches the
// caller: it is returned as fault and the block is released. On any status other than ok the call
// leaves `corners` empty.
[[nodiscard]] boundary_status find_filled_corners(const batch_allocator &allocator,
                                                  std::span<const filled_edge> filled_edges,
                                                  pod_buffer<filled_corner> &corners,
                                                  corner_report &report) noexcept;

// Gives the block back and leaves the buffer empty.
void release_filled_corners(const batch_allocator &allocator,
                            pod_buffer<filled_corner> &corners) noexcept;

} // namespace glintfx::draw2d
