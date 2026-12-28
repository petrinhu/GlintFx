// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_monotone.hpp"

#include "draw2d/exact_cross.hpp"
#include "draw2d/polygon_corner_view.hpp"
#include "draw2d/polygon_monotone_work.hpp"
#include "draw2d/sweep_wave_band.hpp"

// draw2d/polygon_monotone.cpp - R2D-FILL-POLYGON, P5c-2 (Emenda 16, sections 1 and 2). The sweep of
// de Berg, van Kreveld, Overmars and Schwarzkopf (3.2) on the corners: each corner is classified by
// its neighbours and its curve, and the rule of its kind adds the diagonals. The tree holds only
// the edges painted above them, and the helper of each of them is the most recent corner of its
// kind.
namespace glintfx::draw2d {
namespace {

boundary_status from_op(status_op op) noexcept {
    if (op == status_op::ok) {
        return boundary_status::ok;
    }
    return op == status_op::refused ? boundary_status::out_of_memory : boundary_status::fault;
}

// The other end of an edge, from one of its ends.
glintfx::gltfx_vec2_world other_end(const filled_edge &e, glintfx::gltfx_vec2_world at) noexcept {
    return same_point(e.left, at) ? e.right : e.left;
}

// The corners in point_before order, and their edges: every edge is the edge_in of one corner and
// the edge_out of another, and those are the corners at its painted-left end and its start.
boundary_status index_corners(monotone_work &w) noexcept {
    const std::size_t m = w.filled.size();
    if (!reserve_table(w.allocator, w.in_corner, m) ||
        !reserve_table(w.allocator, w.out_corner, m) || !reserve_table(w.allocator, w.helper, m)) {
        return boundary_status::out_of_memory;
    }
    for (std::size_t e = 0; e < m; ++e) {
        w.in_corner.data[e] = k_no_corner;
        w.out_corner.data[e] = k_no_corner;
        w.helper.data[e] = k_no_corner;
    }
    for (std::size_t c = 0; c < w.corners.size(); ++c) {
        const filled_corner &corner = w.corners[c];
        if (corner.edge_in >= m || corner.edge_out >= m) {
            return boundary_status::fault;
        }
        if (w.in_corner.data[corner.edge_in] != k_no_corner ||
            w.out_corner.data[corner.edge_out] != k_no_corner) {
            return boundary_status::fault;
        }
        w.in_corner.data[corner.edge_in] = static_cast<std::uint32_t>(c);
        w.out_corner.data[corner.edge_out] = static_cast<std::uint32_t>(c);
    }
    for (std::size_t e = 0; e < m; ++e) {
        const std::uint32_t in = w.in_corner.data[e];
        const std::uint32_t out = w.out_corner.data[e];
        if (in == k_no_corner || out == k_no_corner) {
            return boundary_status::fault;
        }
        if (!same_point(walk_start(w.filled[e]), w.corners[out].at) ||
            !same_point(walk_end(w.filled[e]), w.corners[in].at)) {
            return boundary_status::fault;
        }
    }
    return boundary_status::ok;
}

// The corners must come in point_before order, so that the corners of one point are contiguous.
boundary_status check_order(monotone_work &w) noexcept {
    for (std::size_t c = 1; c < w.corners.size(); ++c) {
        ++w.report.sort_steps;
        if (point_before(w.corners[c].at, w.corners[c - 1].at)) {
            return boundary_status::fault;
        }
    }
    return boundary_status::ok;
}

// Classifies a corner (Emenda 16, section 1). False on a fault: two neighbours on the same side
// with a zero curve would be two overlapping edges, which P4 has already joined.
bool classify(monotone_work &w, std::uint32_t c, corner_kind &out) noexcept {
    const filled_corner &corner = w.corners[c];
    const glintfx::gltfx_vec2_world v = corner.at;
    const glintfx::gltfx_vec2_world p = other_end(w.filled[corner.edge_in], v);
    const glintfx::gltfx_vec2_world n = other_end(w.filled[corner.edge_out], v);
    ++w.report.predicate_calls;
    const int curve = exact_cross(p, v, v, n).sign;
    const bool p_before = point_before(p, v);
    const bool n_before = point_before(n, v);
    w.report.sort_steps += 2;
    if (p_before == n_before) {
        if (curve == 0) {
            return false;
        }
        if (!p_before) {
            out = curve > 0 ? corner_kind::start : corner_kind::split;
        } else {
            out = curve > 0 ? corner_kind::end : corner_kind::merge;
        }
        return true;
    }
    out = p_before ? corner_kind::regular_above : corner_kind::regular_below;
    return true;
}

// Inserts edge e, with helper c. The edge must be in tree order: a fault otherwise.
boundary_status insert_edge(monotone_work &w, std::uint32_t e, std::uint32_t c) noexcept {
    if (!in_tree_order(w.filled[e])) {
        return boundary_status::fault;
    }
    const status_order order{cmp_insert, &w.cmp};
    const boundary_status st = from_op(status_insert(w.allocator, w.tree, e, order));
    if (st != boundary_status::ok) {
        return st;
    }
    ++w.active;
    w.helper.data[e] = c;
    return boundary_status::ok;
}

// Removes edge e from the tree, with its helper.
boundary_status erase_edge(monotone_work &w, std::uint32_t e) noexcept {
    if (!in_tree_order(w.filled[e])) {
        return boundary_status::fault;
    }
    const status_order order{cmp_delete, &w.cmp};
    const boundary_status st = from_op(status_erase(w.tree, e, order));
    if (st != boundary_status::ok) {
        return st;
    }
    --w.active;
    w.helper.data[e] = k_no_corner;
    return boundary_status::ok;
}

// A diagonal between two corners. Never between two corners of one point: its length would be zero.
boundary_status add_diagonal(monotone_work &w, std::uint32_t a, std::uint32_t b) noexcept {
    if (same_point(w.corners[a].at, w.corners[b].at)) {
        return boundary_status::fault;
    }
    if (!ensure_room(w.allocator, w.diag_ends, 2)) {
        return boundary_status::out_of_memory;
    }
    w.diag_ends.data[w.diag_ends.size++] = a;
    w.diag_ends.data[w.diag_ends.size++] = b;
    ++w.diagonal_count;
    return boundary_status::ok;
}

// The diagonal from c to the helper of e, when that helper is a merge (the rule of a merge and of a
// regular vertex with the interior above).
boundary_status diag_to_merge_helper(monotone_work &w, std::uint32_t c, std::uint32_t e) noexcept {
    const std::uint32_t h = w.helper.data[e];
    if (h == k_no_corner) {
        return boundary_status::fault;
    }
    if (w.kind.data[h] != corner_kind::merge) {
        return boundary_status::ok;
    }
    return add_diagonal(w, c, h);
}

// The edge directly below the point of the sweep, charged as a descent of the tree.
boundary_status find_below_edge(monotone_work &w, std::uint32_t &out) noexcept {
    std::uint64_t height = 0;
    while ((std::uint64_t{1} << height) < w.active + 1) {
        ++height;
    }
    w.find_below_charge += 2 * height + 1;
    const band_query query{w.allocator, w.tree, w.cmp.view, w.cmp.point};
    if (!find_below(query, out)) {
        return boundary_status::fault;
    }
    return boundary_status::ok;
}

// The removal part of the rule of a corner: the kinds that take edge_in out of the tree. It runs
// for every corner of a point before any insertion of that point (Emenda 16 section 2, with the
// order of P5b: a point's finishes leave the tree before its starts enter it, because the
// comparator of the tree orders two segments through one point only against a tree that has no
// segment ending there as a start).
boundary_status erase_part(monotone_work &w, std::uint32_t c) noexcept {
    const filled_corner &corner = w.corners[c];
    w.cmp.point = sweep_point{false, corner.at, 0, 0};
    switch (w.kind.data[c]) {
    case corner_kind::end:
    case corner_kind::merge:
    case corner_kind::regular_above: {
        const boundary_status st = diag_to_merge_helper(w, c, corner.edge_in);
        return st != boundary_status::ok ? st : erase_edge(w, corner.edge_in);
    }
    case corner_kind::start:
    case corner_kind::split:
    case corner_kind::regular_below:
        return boundary_status::ok;
    }
    return boundary_status::fault;
}

// The insertion part of the rule of a corner (Emenda 16, section 2), after every removal of its
// point. The split (Emenda 16): the edge below takes the vertex as its helper, after a diagonal to
// the helper it had, and the edge that starts here enters the tree.
boundary_status insert_split(monotone_work &w, std::uint32_t c) noexcept {
    std::uint32_t below = 0;
    boundary_status st = find_below_edge(w, below);
    if (st != boundary_status::ok) {
        return st;
    }
    const std::uint32_t h = w.helper.data[below];
    if (h == k_no_corner) {
        return boundary_status::fault;
    }
    st = add_diagonal(w, c, h);
    if (st != boundary_status::ok) {
        return st;
    }
    w.helper.data[below] = c;
    return insert_edge(w, w.corners[c].edge_out, c);
}

// A merge, or a regular vertex with the interior below: no insertion. The edge directly below takes
// the vertex as its helper, after a diagonal to the helper it had when that helper is a merge.
boundary_status update_below_helper(monotone_work &w, std::uint32_t c) noexcept {
    std::uint32_t below = 0;
    const boundary_status st = find_below_edge(w, below);
    if (st != boundary_status::ok) {
        return st;
    }
    const boundary_status diag = diag_to_merge_helper(w, c, below);
    if (diag != boundary_status::ok) {
        return diag;
    }
    w.helper.data[below] = c;
    return boundary_status::ok;
}

// The insertion part of the rule of a corner (Emenda 16, section 2), after every removal of its
// point.
boundary_status insert_part(monotone_work &w, std::uint32_t c) noexcept {
    const filled_corner &corner = w.corners[c];
    w.cmp.point = sweep_point{false, corner.at, 0, 0};
    switch (w.kind.data[c]) {
    case corner_kind::start:
    case corner_kind::regular_above:
        return insert_edge(w, corner.edge_out, c);
    case corner_kind::end:
        return boundary_status::ok;
    case corner_kind::split:
        return insert_split(w, c);
    case corner_kind::merge:
    case corner_kind::regular_below:
        return update_below_helper(w, c);
    }
    return boundary_status::fault;
}

} // namespace

boundary_status prepare_sweep(monotone_work &w) noexcept {
    if (!build_corner_view(w.allocator, w.filled, w.view)) {
        return boundary_status::out_of_memory;
    }
    w.cmp.view = sweep_side_view{w.view.data, &w.report.predicate_calls};
    if (!status_init(w.allocator, w.tree)) {
        return boundary_status::out_of_memory;
    }
    return boundary_status::ok;
}

namespace {

// Classifies every corner, in order.
boundary_status classify_all(monotone_work &w) noexcept {
    for (std::size_t c = 0; c < w.corners.size(); ++c) {
        corner_kind k = corner_kind::start;
        if (!classify(w, static_cast<std::uint32_t>(c), k)) {
            return boundary_status::fault;
        }
        w.kind.data[c] = k;
    }
    return boundary_status::ok;
}

// One point at a time: every removal of the point, then every insertion of it.
boundary_status run_points(monotone_work &w) noexcept {
    const std::size_t n = w.corners.size();
    std::size_t first = 0;
    while (first < n) {
        std::size_t last = first + 1;
        while (last < n && same_point(w.corners[last].at, w.corners[first].at)) {
            ++last;
        }
        for (std::size_t c = first; c < last; ++c) {
            const boundary_status st = erase_part(w, static_cast<std::uint32_t>(c));
            if (st != boundary_status::ok) {
                return st;
            }
        }
        for (std::size_t c = first; c < last; ++c) {
            const boundary_status st = insert_part(w, static_cast<std::uint32_t>(c));
            if (st != boundary_status::ok) {
                return st;
            }
        }
        first = last;
    }
    return boundary_status::ok;
}

} // namespace

boundary_status sweep_corners(monotone_work &w) noexcept {
    const std::size_t n = w.corners.size();
    if (!reserve_table(w.allocator, w.kind, n)) {
        return boundary_status::out_of_memory;
    }
    boundary_status st = check_order(w);
    if (st != boundary_status::ok) {
        return st;
    }
    st = index_corners(w);
    if (st != boundary_status::ok) {
        return st;
    }
    st = classify_all(w);
    if (st != boundary_status::ok) {
        return st;
    }
    st = run_points(w);
    if (st != boundary_status::ok) {
        return st;
    }
    return w.active == 0 ? boundary_status::ok : boundary_status::fault;
}

void release_work(monotone_work &w) noexcept {
    status_release(w.allocator, w.tree);
    release_table(w.allocator, w.view);
    release_table(w.allocator, w.helper);
    release_table(w.allocator, w.kind);
    release_table(w.allocator, w.in_corner);
    release_table(w.allocator, w.out_corner);
    release_table(w.allocator, w.diag_ends);
    release_table(w.allocator, w.group_of);
    release_table(w.allocator, w.group_start);
    release_table(w.allocator, w.cursor);
    release_table(w.allocator, w.out_list);
    release_table(w.allocator, w.dir_from);
    release_table(w.allocator, w.dir_to);
    release_table(w.allocator, w.visited);
    release_table(w.allocator, w.ring);
}

boundary_status partition_monotone(const batch_allocator &allocator, const monotone_input &input,
                                   monotone_set &set, monotone_report &report) noexcept {
    set = {};
    report = {};
    monotone_work w{allocator, input.filled_edges, input.corners, report};
    boundary_status st = prepare_sweep(w);
    if (st == boundary_status::ok) {
        st = sweep_corners(w);
    }
    if (st == boundary_status::ok) {
        st = trace_regions(w, set);
    }
    report.tree_visits = w.tree.visits;
    report.find_below_charge = w.find_below_charge;
    report.diagonals = w.diagonal_count;
    report.region_count = set.monotone_ends.size;
    report.cost =
        report.tree_visits + report.predicate_calls + report.find_below_charge + report.sort_steps;
    release_work(w);
    if (st != boundary_status::ok) {
        release_monotone_set(allocator, set);
    }
    return st;
}

void release_monotone_set(const batch_allocator &allocator, monotone_set &set) noexcept {
    release_table(allocator, set.monotone_points);
    release_table(allocator, set.monotone_ends);
    set = {};
}

} // namespace glintfx::draw2d
