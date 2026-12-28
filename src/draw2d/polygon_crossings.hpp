// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>

#include <glintfx/core/vec2.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"

// draw2d/polygon_crossings.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0207, D-WP1-0215, D-WP1-0225,
// D-WP1-0253). The sweep: it splits every edge of one polygon call at every point where two edges
// meet, and merges the pieces that coincide. The decisions are exact on the stored positions
// (polygon_pair); each new point is rounded to single precision, and the round repeats on the new
// pieces until none meets another in a way that splits it. The count of points the sweep creates is
// bounded by an internal ceiling: past it, the call is refused (too_many_crossings). Pure: no
// operating system.
namespace glintfx::draw2d {

// The internal ceiling of points created in one call (DIV-2 of the audit: a constant of the code,
// not part of the public promise, which only guarantees the floor of D-WP1-0215).
inline constexpr std::size_t k_polygon_internal_crossing_ceiling = std::size_t{1} << 17;

enum class crossing_status : std::uint8_t {
    ok,
    too_many_crossings,
    out_of_memory,
};

// What the sweep did, for the tests and for the audit (the R_max of D-WP1-0253 is measured from
// it).
struct crossing_report {
    std::size_t input_crossings = 0; // the floor's unit, counted by the first wave
    std::size_t created_points = 0;  // the same unit, summed over every wave
    std::size_t rounds = 0;          // the number of waves run (D-WP1-0284, Emenda 2)
    std::size_t comparisons = 0;     // cost: queue comparisons and exact predicate calls
    bool wave_limit_hit = false;     // the third wave still moved a point: the call is refused
    bool order_fault = false;        // an internal order fault in some wave: must stay false (G6)
};

// Splits `edges` (as build_polygon_edges gives them) into `pieces`. `pieces` holds the result only
// on ok; on the other statuses it is left as the sweep had it, and the caller degrades (R3).
[[nodiscard]] crossing_status split_polygon_edges(const batch_allocator &allocator,
                                                  const pod_buffer<polygon_edge> &edges,
                                                  pod_buffer<polygon_piece> &swept_pieces,
                                                  crossing_report &report) noexcept;

} // namespace glintfx::draw2d
