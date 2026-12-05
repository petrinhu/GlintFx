// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/polygon_scan.hpp"

#include "draw2d/polygon_pair.hpp"

namespace glintfx::draw2d {

namespace {

// Appends the splits of one pair to the events, as events for the piece indices i and j. False when
// the events could not grow.
bool push_pair_events(const batch_allocator &allocator, std::size_t i, std::size_t j,
                      const pair_outcome &outcome, scan_result &result) noexcept {
    for (std::uint32_t k = 0; k < outcome.split_count; ++k) {
        if (!ensure_room(allocator, result.events, 1)) {
            return false;
        }
        const std::size_t target = outcome.splits[k].target == 0 ? i : j;
        result.events.data[result.events.size] =
            split_event{static_cast<std::uint32_t>(target), outcome.splits[k].point};
        ++result.events.size;
    }
    return true;
}

// Every piece after i whose left end is not beyond the right end of i: the only ones that can meet
// it.
bool scan_partners(const batch_allocator &allocator, const pod_buffer<polygon_piece> &pieces,
                   std::size_t i, scan_result &result) noexcept {
    for (std::size_t j = i + 1; j < pieces.size; ++j) {
        if (point_before(pieces.data[i].right, pieces.data[j].left)) {
            break;
        }
        ++result.comparisons;
        const pair_outcome outcome =
            classify_pair(piece_as_edge(pieces.data[i]), piece_as_edge(pieces.data[j]));
        if (outcome.counted == 0) {
            continue;
        }
        result.counted += outcome.counted;
        if (!push_pair_events(allocator, i, j, outcome, result)) {
            return false;
        }
    }
    return true;
}

} // namespace

bool scan_round(const batch_allocator &allocator, const pod_buffer<polygon_piece> &pieces,
                scan_result &result) noexcept {
    for (std::size_t i = 0; i < pieces.size; ++i) {
        if (!scan_partners(allocator, pieces, i, result)) {
            return false;
        }
    }
    return true;
}

} // namespace glintfx::draw2d
