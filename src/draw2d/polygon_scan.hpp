// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <glintfx/core/vec2.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_piece.hpp"

// draw2d/polygon_scan.hpp - R2D-FILL-POLYGON, P4. One round of the sweep: every pair of pieces that
// can meet is classified exactly (polygon_pair), and each split point it asks for becomes an event:
// a point to put into a piece. Candidates come from the sorted order of left ends, so the scan
// stops at the first piece whose left end lies beyond the right end of the current one. Pure: no
// operating system.
namespace glintfx::draw2d {

// A point to put into the piece with index `target` of the round's list.
struct split_event {
    std::uint32_t target = 0;
    glintfx::gltfx_vec2_world point{};
};

// What one round produced. `events` is owned by the caller and released with the allocator.
struct scan_result {
    pod_buffer<split_event> events;
    std::size_t counted = 0;     // the unit of D-WP1-0215, summed over the pairs of this round
    std::size_t comparisons = 0; // exact pair tests performed in this round
};

// Scans `pieces` (sorted by piece_before) and fills `result`, which must be empty on entry. False
// when the allocator refused the events; the caller then refuses the call.
[[nodiscard]] bool scan_round(const batch_allocator &allocator,
                              const pod_buffer<polygon_piece> &pieces,
                              scan_result &result) noexcept;

} // namespace glintfx::draw2d
