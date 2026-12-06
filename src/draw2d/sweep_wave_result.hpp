// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_scan.hpp"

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
    std::uint64_t comparisons = 0; // cost: queue comparisons and exact predicate calls
};

} // namespace glintfx::draw2d
