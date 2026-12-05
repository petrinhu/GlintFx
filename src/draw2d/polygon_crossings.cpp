// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/polygon_crossings.hpp"

#include <algorithm>
#include <utility>

#include "draw2d/polygon_rebuild.hpp"
#include "draw2d/polygon_scan.hpp"

namespace glintfx::draw2d {

namespace {

// The canonical piece of one input edge: its ends in lexicographic order, the weight of its
// direction.
polygon_piece canonical_piece(const polygon_edge &e) noexcept {
    if (point_before(e.to, e.from)) {
        return polygon_piece{e.to, e.from, -1};
    }
    return polygon_piece{e.from, e.to, 1};
}

bool make_initial(const batch_allocator &allocator, const pod_buffer<polygon_edge> &edges,
                  pod_buffer<polygon_piece> &out) noexcept {
    for (std::size_t i = 0; i < edges.size; ++i) {
        if (!ensure_room(allocator, out, 1)) {
            return false;
        }
        out.data[out.size++] = canonical_piece(edges.data[i]);
    }
    return true;
}

void release_buffer(const batch_allocator &allocator, auto &buffer) noexcept {
    if (buffer.data != nullptr) {
        allocator.release(buffer.data);
    }
    buffer = {};
}

// Adds the weights of the adjacent pieces that coincide, and drops the ones whose weights cancel.
void merge_coincident(pod_buffer<polygon_piece> &pieces) noexcept {
    std::size_t kept = 0;
    for (std::size_t r = 0; r < pieces.size; ++r) {
        if (kept > 0 && same_point(pieces.data[kept - 1].left, pieces.data[r].left) &&
            same_point(pieces.data[kept - 1].right, pieces.data[r].right)) {
            pieces.data[kept - 1].weight += pieces.data[r].weight;
        } else {
            pieces.data[kept++] = pieces.data[r];
        }
    }
    std::size_t out = 0;
    for (std::size_t r = 0; r < kept; ++r) {
        if (pieces.data[r].weight != 0) {
            pieces.data[out++] = pieces.data[r];
        }
    }
    pieces.size = out;
}

crossing_status copy_out(const batch_allocator &allocator, const pod_buffer<polygon_piece> &from,
                         pod_buffer<polygon_piece> &to) noexcept {
    for (std::size_t i = 0; i < from.size; ++i) {
        if (!ensure_room(allocator, to, 1)) {
            return crossing_status::out_of_memory;
        }
        to.data[to.size++] = from.data[i];
    }
    return crossing_status::ok;
}

// One round: scan, count against the ceiling, cut. Returns ok with `done` set when no pair counts.
crossing_status run_round(const batch_allocator &allocator, pod_buffer<polygon_piece> &current,
                          pod_buffer<polygon_piece> &next, crossing_report &report,
                          bool &done) noexcept {
    scan_result scan;
    const bool scanned = scan_round(allocator, current, scan);
    ++report.rounds;
    report.comparisons += scan.comparisons;
    if (!scanned) {
        release_buffer(allocator, scan.events);
        return crossing_status::out_of_memory;
    }
    done = scan.counted == 0;
    if (done) {
        release_buffer(allocator, scan.events);
        return crossing_status::ok;
    }
    if (report.rounds == 1) {
        report.input_crossings = scan.counted;
    }
    report.created_points += scan.counted;
    if (report.created_points > k_polygon_internal_crossing_ceiling) {
        release_buffer(allocator, scan.events);
        return crossing_status::too_many_crossings;
    }
    next.size = 0;
    const bool rebuilt = rebuild_pieces(allocator, current, scan.events, next);
    release_buffer(allocator, scan.events);
    if (!rebuilt) {
        return crossing_status::out_of_memory;
    }
    std::swap(current, next);
    return crossing_status::ok;
}

// The rounds, until one of them finds no pair that splits. `current` holds the result on ok.
crossing_status run_rounds(const batch_allocator &allocator, const pod_buffer<polygon_edge> &edges,
                           pod_buffer<polygon_piece> &current, pod_buffer<polygon_piece> &next,
                           crossing_report &report) noexcept {
    if (!make_initial(allocator, edges, current)) {
        return crossing_status::out_of_memory;
    }
    for (;;) {
        std::sort(current.data, current.data + current.size, piece_before);
        bool done = false;
        const crossing_status st = run_round(allocator, current, next, report, done);
        if (st != crossing_status::ok || done) {
            return st;
        }
    }
}

} // namespace

crossing_status split_polygon_edges(const batch_allocator &allocator,
                                    const pod_buffer<polygon_edge> &edges,
                                    pod_buffer<polygon_piece> &pieces,
                                    crossing_report &report) noexcept {
    report = crossing_report{};
    pod_buffer<polygon_piece> current;
    pod_buffer<polygon_piece> next;
    crossing_status st = run_rounds(allocator, edges, current, next, report);
    if (st == crossing_status::ok) {
        std::sort(current.data, current.data + current.size, piece_before);
        merge_coincident(current);
        st = copy_out(allocator, current, pieces);
    }
    release_buffer(allocator, current);
    release_buffer(allocator, next);
    return st;
}

} // namespace glintfx::draw2d
