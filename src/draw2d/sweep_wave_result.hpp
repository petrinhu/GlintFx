// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_rebuild.hpp"

// draw2d/sweep_wave_result.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, §1 and §3). What one
// static sweep wave hands back: the cuts to apply between this wave and the next, the unit it
// counted, and whether it moved a point. Pure: no operating system.
namespace glintfx::draw2d {

enum class wave_status : std::uint8_t {
    ok,
    too_many_crossings, // a pair ceiling was reached, or the internal order fault (never published)
    out_of_memory,
};

struct wave_result {
    pod_buffer<split_event> cuts{}; // targets are indices into the wave's pieces
    std::size_t counted = 0;        // the floor's unit, of this wave alone
    bool moved = false; // a proper crossing whose rounded point is not the exact crossing
    // cost (D-WP1-0280, item 1): comparisons is the sum of the four parts, each read on its own
    std::uint64_t comparisons = 0;
    std::uint64_t queue_comparisons = 0; // event queue comparisons
    std::uint64_t predicate_calls = 0;   // exact side and crossing predicates
    std::uint64_t tree_visits = 0;       // AA status tree nodes visited
    std::uint64_t classify_calls = 0;    // pair classifications (crosses_properly and cut_pair)
    bool order_fault = false; // internal order fault: never published, see crossing_status
};

} // namespace glintfx::draw2d
