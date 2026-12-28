// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_edges.hpp"

#include <algorithm>

namespace glintfx::draw2d {

namespace {

// Writes signed zero as +0.0: -0.0 + 0.0 is +0.0 under round to nearest, and a nonzero value is
// unchanged.
glintfx::gltfx_vec2_world plus_zero(glintfx::gltfx_vec2_world v) noexcept {
    return glintfx::gltfx_vec2_world{v.x + 0.0, v.y + 0.0};
}

bool same_point(glintfx::gltfx_vec2_world p, glintfx::gltfx_vec2_world q) noexcept {
    return p.x == q.x && p.y == q.y;
}

// Appends one edge, unless it has zero length (it covers nothing). False when the buffer could
// not grow.
bool push_edge(const batch_allocator &allocator, glintfx::gltfx_vec2_world from,
               glintfx::gltfx_vec2_world to, pod_buffer<polygon_edge> &edges) noexcept {
    const glintfx::gltfx_vec2_world a = plus_zero(from);
    const glintfx::gltfx_vec2_world b = plus_zero(to);
    if (same_point(a, b)) {
        return true;
    }
    if (!ensure_room(allocator, edges, 1)) {
        return false;
    }
    edges.data[edges.size] = polygon_edge{a, b};
    ++edges.size;
    return true;
}

// One outline: each point to the next, the last closing to the first.
bool append_outline(const batch_allocator &allocator,
                    std::span<const glintfx::gltfx_vec2_world> outline,
                    pod_buffer<polygon_edge> &edges) noexcept {
    const std::size_t count = outline.size();
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t next = (i + 1 == count) ? 0 : i + 1;
        if (!push_edge(allocator, outline[i], outline[next], edges)) {
            return false;
        }
    }
    return true;
}

// The edge's endpoint that comes first in the sweep, and the one that comes last.
glintfx::gltfx_vec2_world left_end(const polygon_edge &e) noexcept {
    return point_before(e.to, e.from) ? e.to : e.from;
}

glintfx::gltfx_vec2_world right_end(const polygon_edge &e) noexcept {
    return point_before(e.to, e.from) ? e.from : e.to;
}

// True when the edge runs from its left end to its right end.
bool runs_left_to_right(const polygon_edge &e) noexcept { return same_point(e.from, left_end(e)); }

} // namespace

bool build_polygon_edges(const batch_allocator &allocator,
                         std::span<const glintfx::gltfx_vec2_world> points,
                         std::span<const std::uint32_t> contour_ends,
                         pod_buffer<polygon_edge> &edges) noexcept {
    if (contour_ends.empty()) {
        return append_outline(allocator, points, edges);
    }
    // The call was checked before (polygon_call_check): the ends do not decrease and the last one
    // is points.size(). A bad end here is skipped, never read out of range.
    std::size_t begin = 0;
    for (const std::uint32_t end : contour_ends) {
        if (end < begin || end > points.size()) {
            return true;
        }
        if (!append_outline(allocator, points.subspan(begin, end - begin), edges)) {
            return false;
        }
        begin = end;
    }
    return true;
}

bool point_before(glintfx::gltfx_vec2_world p, glintfx::gltfx_vec2_world q) noexcept {
    if (p.x != q.x) {
        return p.x < q.x;
    }
    return p.y < q.y;
}

bool edge_before(const polygon_edge &e, const polygon_edge &f) noexcept {
    const glintfx::gltfx_vec2_world el = left_end(e);
    const glintfx::gltfx_vec2_world fl = left_end(f);
    if (!same_point(el, fl)) {
        return point_before(el, fl);
    }
    const glintfx::gltfx_vec2_world er = right_end(e);
    const glintfx::gltfx_vec2_world fr = right_end(f);
    if (!same_point(er, fr)) {
        return point_before(er, fr);
    }
    // Same two ends: the edge that runs left to right comes after the one that runs right to left.
    return !runs_left_to_right(e) && runs_left_to_right(f);
}

// NOLINTNEXTLINE(misc-const-correctness) reason: written through .data (sorted in place).
void sort_polygon_edges(pod_buffer<polygon_edge> &edges) noexcept {
    std::sort(edges.data, edges.data + edges.size, edge_before);
}

} // namespace glintfx::draw2d
