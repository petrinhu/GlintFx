// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_corners.hpp"

#include <span>

#include "draw2d/polygon_corner_order.hpp"
#include "draw2d/polygon_corner_view.hpp"
#include "draw2d/polygon_piece.hpp"

namespace glintfx::draw2d {

namespace {

// Two ends per edge: the left end leaves the edge from its point, the right end arrives at it.
bool fill_incidences(const batch_allocator &allocator, std::span<const filled_edge> filled_edges,
                     pod_buffer<corner_incidence> &incidences) noexcept {
    if (!ensure_room(allocator, incidences, 2 * filled_edges.size())) {
        return false;
    }
    if (filled_edges.empty()) {
        return true;
    }
    if (incidences.data == nullptr) { // unreachable after ensure_room with a non-empty input
        return false;
    }
    for (std::size_t i = 0; i < filled_edges.size(); ++i) {
        const auto edge = static_cast<std::uint32_t>(i);
        incidences.data[incidences.size++] = {filled_edges[i].left, edge, false};
        incidences.data[incidences.size++] = {filled_edges[i].right, edge, true};
    }
    return true;
}

// The sector counterclockwise after an end: left of an edge that leaves, right of one that arrives.
bool painted_after(const corner_incidence &end,
                   std::span<const filled_edge> filled_edges) noexcept {
    const bool on_left = filled_edges[end.edge].filled_on_left;
    return end.incoming ? !on_left : on_left;
}

// The sector clockwise before an end: the mirror of painted_after.
bool painted_before(const corner_incidence &end,
                    std::span<const filled_edge> filled_edges) noexcept {
    const bool on_left = filled_edges[end.edge].filled_on_left;
    return end.incoming ? on_left : !on_left;
}

// One point: every sector between consecutive ends. A painted sector is a corner whose edge_in is
// the counterclockwise end and edge_out the clockwise one. The two sides of a sector must agree.
boundary_status emit_group(const batch_allocator &allocator,
                           std::span<const corner_incidence> group,
                           std::span<const filled_edge> filled_edges,
                           pod_buffer<filled_corner> &corners) noexcept {
    const std::size_t k = group.size();
    if (k < 2) {
        return boundary_status::fault;
    }
    for (std::size_t i = 0; i < k; ++i) {
        const corner_incidence &out = group[i];
        const corner_incidence &in = group[(i + 1) % k];
        const bool painted = painted_after(out, filled_edges);
        if (painted != painted_before(in, filled_edges)) {
            return boundary_status::fault;
        }
        if (painted) {
            if (!ensure_room(allocator, corners, 1)) {
                return boundary_status::out_of_memory;
            }
            corners.data[corners.size++] = {out.at, in.edge, out.edge};
        }
    }
    return boundary_status::ok;
}

boundary_status emit_all(const batch_allocator &allocator, std::span<const corner_incidence> sorted,
                         std::span<const filled_edge> filled_edges,
                         pod_buffer<filled_corner> &corners) noexcept {
    std::size_t begin = 0;
    while (begin < sorted.size()) {
        std::size_t end = begin + 1;
        while (end < sorted.size() && same_point(sorted[end].at, sorted[begin].at)) {
            ++end;
        }
        const boundary_status st =
            emit_group(allocator, sorted.subspan(begin, end - begin), filled_edges, corners);
        if (st != boundary_status::ok) {
            return st;
        }
        begin = end;
    }
    return boundary_status::ok;
}

} // namespace

boundary_status find_filled_corners(const batch_allocator &allocator,
                                    std::span<const filled_edge> filled_edges,
                                    pod_buffer<filled_corner> &corners,
                                    corner_report &report) noexcept {
    corners = {};
    report = {};
    pod_buffer<polygon_piece> view;
    pod_buffer<corner_incidence> incidences;
    boundary_status st = boundary_status::ok;
    if (!build_corner_view(allocator, filled_edges, view) ||
        !fill_incidences(allocator, filled_edges, incidences)) {
        st = boundary_status::out_of_memory;
    }
    std::uint64_t predicates = 0;
    std::uint64_t steps = 0;
    if (st == boundary_status::ok) {
        const sweep_side_view sv{view.data, &predicates};
        sort_incidences(std::span<corner_incidence>{incidences.data, incidences.size}, sv, steps);
        st =
            emit_all(allocator, std::span<const corner_incidence>{incidences.data, incidences.size},
                     filled_edges, corners);
    }
    report.sort_steps = steps;
    report.predicate_calls = predicates;
    report.incidences = incidences.size;
    report.cost = steps + predicates;
    if (view.data != nullptr) {
        allocator.release(view.data);
    }
    if (incidences.data != nullptr) {
        allocator.release(incidences.data);
    }
    if (st != boundary_status::ok) {
        release_filled_corners(allocator, corners);
    }
    return st;
}

void release_filled_corners(const batch_allocator &allocator,
                            pod_buffer<filled_corner> &corners) noexcept {
    if (corners.data != nullptr) {
        allocator.release(corners.data);
    }
    corners = {};
}

} // namespace glintfx::draw2d
