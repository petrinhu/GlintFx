// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_corners.hpp"

// draw2d/polygon_monotone.hpp - R2D-FILL-POLYGON, P5c-2 (Emenda 10 section 2, Emenda 16). The
// partition of the painted set into x-monotone regions, in the order point_before: the sweep of de
// Berg, van Kreveld, Overmars and Schwarzkopf (3.2) on the corners of P5c-1, with diagonals between
// points the boundary already has. No point is made: every position written is a bit-for-bit copy
// of a corner. Pure: no operating system.
namespace glintfx::draw2d {

enum class monotone_chain : std::uint8_t { extreme, lower, upper };

// One vertex of a region. A region is the interval [monotone_ends[i - 1], monotone_ends[i]) of
// monotone_points, with 0 in place of monotone_ends[-1]; its vertices are in point_before order,
// the first and the last are extreme, and the others are lower or upper.
struct monotone_point {
    glintfx::gltfx_vec2_world at;
    monotone_chain chain;
};

// The regions. monotone_ends uses an exclusive end, as contour_ends does (D-WP1-0212).
struct monotone_set {
    pod_buffer<monotone_point> monotone_points{};
    pod_buffer<std::uint32_t> monotone_ends{};
};

// What the call reads: the boundary of P5b and its corners of P5c-1, grouped so the call takes at
// most four parameters (GL-17).
struct monotone_input {
    std::span<const filled_edge> filled_edges;
    std::span<const filled_corner> corners;
};

// The cost of the call (Emenda 11 and 14): every node visited by the status tree, every exact
// predicate, every charged descent of find_below, and every comparison of the angular orders.
struct monotone_report {
    std::uint64_t cost = 0;
    std::uint64_t tree_visits = 0;       // measured: nodes visited by insert and erase
    std::uint64_t predicate_calls = 0;   // measured: exact predicates of the side tests
    std::uint64_t find_below_charge = 0; // charged: 2 * ceil(log2(A + 1)) + 1 per descent
    std::uint64_t sort_steps = 0;        // measured: comparisons of the angular orders
    std::uint64_t diagonals = 0;         // diagonals added by the sweep
    std::uint64_t region_count = 0;      // regions written
};

// Writes the regions to `set`. On ok the caller releases the set. Any other status leaves `set`
// empty and every block released.
[[nodiscard]] boundary_status partition_monotone(const batch_allocator &allocator,
                                                 const monotone_input &input, monotone_set &set,
                                                 monotone_report &report) noexcept;

// Gives every block back and leaves the set empty.
void release_monotone_set(const batch_allocator &allocator, monotone_set &set) noexcept;

} // namespace glintfx::draw2d
