// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>

#include "draw2d/exact_cross.hpp"
#include "draw2d/polygon_monotone_work.hpp"

// draw2d/polygon_monotone_regions.cpp - R2D-FILL-POLYGON, P5c-2 (Emenda 10 section 2, Emenda 16).
// The regions of the diagonal subdivision. Every boundary edge is a directed edge with the painted
// side on its left, and every diagonal is two directed edges, one each way. The face on the left of
// a directed edge is traced by taking, at each end, the first out edge clockwise from the reverse
// of the incoming one. Each traced cycle is one region: it is x-monotone (point_before), and its
// vertices are split into the lower chain (the forward path from the minimum to the maximum) and
// the upper chain.
namespace glintfx::draw2d {
namespace {

// 0 for the directions with angle in [0, pi), 1 for [pi, 2 pi), measured from v.
int half_of(glintfx::gltfx_vec2_world v, glintfx::gltfx_vec2_world p) noexcept {
    return (p.y > v.y || (p.y == v.y && p.x > v.x)) ? 0 : 1;
}

// The direction to a comes before the direction to b, counterclockwise from angle 0 around v.
// Counted: every exact predicate is a predicate call.
bool ccw_before(monotone_work &w, glintfx::gltfx_vec2_world v, glintfx::gltfx_vec2_world a,
                glintfx::gltfx_vec2_world b) noexcept {
    const int ha = half_of(v, a);
    const int hb = half_of(v, b);
    if (ha != hb) {
        return ha < hb;
    }
    ++w.report.predicate_calls;
    return exact_cross(v, a, v, b).sign > 0;
}

glintfx::gltfx_vec2_world point_of(const monotone_work &w, std::uint32_t corner) noexcept {
    return w.corners[corner].at;
}

// The directed edges: the boundary, then the two directions of every diagonal.
boundary_status build_directed(monotone_work &w) noexcept {
    const std::size_t m = w.filled.size();
    const std::size_t total = m + 2 * w.diagonal_count;
    if (!reserve_table(w.allocator, w.dir_from, total) ||
        !reserve_table(w.allocator, w.dir_to, total)) {
        return boundary_status::out_of_memory;
    }
    for (std::size_t e = 0; e < m; ++e) {
        w.dir_from.data[e] = w.out_corner.data[e];
        w.dir_to.data[e] = w.in_corner.data[e];
    }
    std::size_t d = m;
    for (std::size_t i = 0; i < w.diagonal_count; ++i) {
        const std::uint32_t a = w.diag_ends.data[2 * i];
        const std::uint32_t b = w.diag_ends.data[2 * i + 1];
        w.dir_from.data[d] = a;
        w.dir_to.data[d] = b;
        ++d;
        w.dir_from.data[d] = b;
        w.dir_to.data[d] = a;
        ++d;
    }
    return boundary_status::ok;
}

// Groups the corners by point (contiguous, since they are in point_before order), then the directed
// edges by the group of their start, counting sort.
boundary_status group_directed(monotone_work &w) noexcept {
    const std::size_t n = w.corners.size();
    if (!reserve_table(w.allocator, w.group_of, n)) {
        return boundary_status::out_of_memory;
    }
    std::uint32_t groups = 0;
    for (std::size_t c = 0; c < n; ++c) {
        if (c > 0 && !same_point(w.corners[c].at, w.corners[c - 1].at)) {
            ++groups;
        }
        w.group_of.data[c] = groups;
    }
    const std::size_t group_count = n == 0 ? 0 : static_cast<std::size_t>(groups) + 1;
    const std::size_t total = w.dir_from.size;
    if (!reserve_table(w.allocator, w.group_start, group_count + 1) ||
        !reserve_table(w.allocator, w.cursor, group_count) ||
        !reserve_table(w.allocator, w.out_list, total)) {
        return boundary_status::out_of_memory;
    }
    for (std::size_t g = 0; g <= group_count; ++g) {
        w.group_start.data[g] = 0;
    }
    for (std::size_t d = 0; d < total; ++d) {
        ++w.group_start.data[w.group_of.data[w.dir_from.data[d]] + 1];
    }
    for (std::size_t g = 0; g < group_count; ++g) {
        w.group_start.data[g + 1] += w.group_start.data[g];
        w.cursor.data[g] = w.group_start.data[g];
    }
    for (std::size_t d = 0; d < total; ++d) {
        const std::uint32_t g = w.group_of.data[w.dir_from.data[d]];
        w.out_list.data[w.cursor.data[g]++] = static_cast<std::uint32_t>(d);
    }
    return boundary_status::ok;
}

// Sorts the out edges of every point by the angle of their direction, counterclockwise.
void sort_groups(monotone_work &w) noexcept {
    const std::size_t group_count = w.group_start.size == 0 ? 0 : w.group_start.size - 1;
    for (std::size_t g = 0; g < group_count; ++g) {
        const std::uint32_t lo = w.group_start.data[g];
        const std::uint32_t hi = w.group_start.data[g + 1];
        if (hi - lo < 2) {
            continue;
        }
        const glintfx::gltfx_vec2_world v = point_of(w, w.dir_from.data[w.out_list.data[lo]]);
        std::sort(w.out_list.data + lo, w.out_list.data + hi,
                  [&w, v](std::uint32_t x, std::uint32_t y) noexcept {
                      ++w.report.sort_steps;
                      return ccw_before(w, v, point_of(w, w.dir_to.data[x]),
                                        point_of(w, w.dir_to.data[y]));
                  });
    }
}

// The directed edge that follows d around the face on its left: at the end of d, the first out edge
// clockwise from the reverse of d. Found by a counted binary search over the sorted out edges.
boundary_status next_directed(monotone_work &w, std::uint32_t d, std::uint32_t &out) noexcept {
    const std::uint32_t end_corner = w.dir_to.data[d];
    const std::uint32_t g = w.group_of.data[end_corner];
    const std::uint32_t lo = w.group_start.data[g];
    const std::uint32_t hi = w.group_start.data[g + 1];
    if (lo == hi) {
        return boundary_status::fault;
    }
    const glintfx::gltfx_vec2_world v = point_of(w, end_corner);
    const glintfx::gltfx_vec2_world back = point_of(w, w.dir_from.data[d]);
    std::uint32_t first = lo;
    std::uint32_t count = hi - lo;
    while (count > 0) {
        const std::uint32_t step = count / 2;
        const std::uint32_t mid = first + step;
        ++w.report.sort_steps;
        if (ccw_before(w, v, point_of(w, w.dir_to.data[w.out_list.data[mid]]), back)) {
            first = mid + 1;
            count -= step + 1;
        } else {
            count = step;
        }
    }
    // An out edge with the direction of the reverse one is the reverse of a diagonal (the same
    // segment, allowed: it is excluded by taking the strict predecessor). Any other is an overlap.
    if (first < hi) {
        const glintfx::gltfx_vec2_world along = point_of(w, w.dir_to.data[w.out_list.data[first]]);
        if (!ccw_before(w, v, back, along) && !same_point(along, back)) {
            return boundary_status::fault;
        }
    }
    out = first == lo ? w.out_list.data[hi - 1] : w.out_list.data[first - 1];
    return boundary_status::ok;
}

// One traced cycle, in ring[0, len): writes its region to the set, monotone.
// The least and the greatest point of a cycle in point_before. False when they coincide.
bool find_extremes(monotone_work &w, std::size_t len, std::size_t &imin,
                   std::size_t &imax) noexcept {
    const auto pt = [&w](std::size_t k) noexcept { return point_of(w, w.ring.data[k]); };
    imin = 0;
    imax = 0;
    for (std::size_t k = 1; k < len; ++k) {
        ++w.report.sort_steps;
        if (point_before(pt(k), pt(imin))) {
            imin = k;
        }
        ++w.report.sort_steps;
        if (point_before(pt(imax), pt(k))) {
            imax = k;
        }
    }
    return imin != imax;
}

// Writes the vertices of one cycle: the lower chain (forward from the minimum) and the upper chain
// (backward from it) merged in point_before order, between the two extremes. Room is already there.
void write_chains(monotone_work &w, monotone_set &set, std::size_t len, std::size_t imin,
                  std::size_t imax) noexcept {
    const auto pt = [&w](std::size_t k) noexcept { return point_of(w, w.ring.data[k]); };
    const std::size_t forward = (imax + len - imin) % len;
    const std::size_t nl = forward - 1;
    const std::size_t nu = len - 2 - nl;
    const auto push = [&set](glintfx::gltfx_vec2_world at, monotone_chain chain) noexcept {
        set.monotone_points.data[set.monotone_points.size++] = monotone_point{at, chain};
    };
    push(pt(imin), monotone_chain::extreme);
    std::size_t a = 0;
    std::size_t b = 0;
    while (a < nl || b < nu) {
        const std::size_t lower = (imin + 1 + a) % len;
        const std::size_t upper = (imin + len - 1 - b) % len;
        bool take_lower = b >= nu;
        if (!take_lower && a < nl) {
            ++w.report.sort_steps;
            take_lower = point_before(pt(lower), pt(upper));
        }
        if (take_lower) {
            push(pt(lower), monotone_chain::lower);
            ++a;
        } else {
            push(pt(upper), monotone_chain::upper);
            ++b;
        }
    }
    push(pt(imax), monotone_chain::extreme);
}

// One traced cycle, in ring[0, len): writes its region to the set, monotone.
boundary_status emit_region(monotone_work &w, monotone_set &set, std::size_t len) noexcept {
    std::size_t imin = 0;
    std::size_t imax = 0;
    if (len < 3 || !find_extremes(w, len, imin, imax)) {
        return boundary_status::fault;
    }
    if (!ensure_room(w.allocator, set.monotone_points, len) ||
        !ensure_room(w.allocator, set.monotone_ends, 1)) {
        return boundary_status::out_of_memory;
    }
    write_chains(w, set, len, imin, imax);
    set.monotone_ends.data[set.monotone_ends.size++] =
        static_cast<std::uint32_t>(set.monotone_points.size);
    return boundary_status::ok;
}

} // namespace

namespace {

// Traces the face on the left of the directed edge d0, and writes its region.
boundary_status trace_cycle(monotone_work &w, monotone_set &set, std::uint32_t d0) noexcept {
    std::size_t len = 0;
    std::uint32_t d = d0;
    for (;;) {
        if (w.visited.data[d] != 0) {
            return boundary_status::fault;
        }
        w.visited.data[d] = 1;
        w.ring.data[len++] = w.dir_from.data[d];
        std::uint32_t next = 0;
        const boundary_status st = next_directed(w, d, next);
        if (st != boundary_status::ok) {
            return st;
        }
        if (next == d0) {
            break;
        }
        d = next;
    }
    return emit_region(w, set, len);
}

} // namespace

boundary_status trace_regions(monotone_work &w, monotone_set &set) noexcept {
    boundary_status st = build_directed(w);
    if (st != boundary_status::ok) {
        return st;
    }
    st = group_directed(w);
    if (st != boundary_status::ok) {
        return st;
    }
    sort_groups(w);
    const std::size_t total = w.dir_from.size;
    if (!reserve_table(w.allocator, w.visited, total) ||
        !reserve_table(w.allocator, w.ring, total)) {
        return boundary_status::out_of_memory;
    }
    for (std::size_t d = 0; d < total; ++d) {
        w.visited.data[d] = 0;
    }
    for (std::uint32_t d0 = 0; d0 < total; ++d0) {
        if (w.visited.data[d0] == 0) {
            st = trace_cycle(w, set, d0);
            if (st != boundary_status::ok) {
                return st;
            }
        }
    }
    return boundary_status::ok;
}

} // namespace glintfx::draw2d
