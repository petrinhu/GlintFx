// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstdint>
#include <print>
#include <span>
#include <string_view>
#include <vector>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_edges.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_edges_test.cpp - R2D-FILL-POLYGON, P3. The edges of the outlines and their sweep order.
// Enumeration CLOSED, printed as "casos=N" (GL-40: zero cases refuse the gate).
//
// RED, SEEN: the stub in src/draw2d/polygon_edges.cpp returns no edges and an order that never
// holds, so the assertions below fail (log in .trabalho/logs-p1/p3-red.log).

using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::build_polygon_edges;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::edge_before;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::point_before;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::sort_polygon_edges;

namespace {

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("polygon_edges_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// The edges a build gives back belong to the caller (polygon_edges.hpp): each case gives them
// back, because the leak sanitizer counts a buffer no one releases.
void release_edges(pod_buffer<polygon_edge> &edges) noexcept {
    default_batch_allocator().release(edges.data);
    edges = {};
}

pod_buffer<polygon_edge> build(std::span<const gltfx_vec2_world> points,
                               std::span<const std::uint32_t> ends) {
    pod_buffer<polygon_edge> edges;
    const bool built = build_polygon_edges(default_batch_allocator(), points, ends, edges);
    GLINTFX_CHECK(built);
    return edges;
}

bool same_edge(const polygon_edge &e, const polygon_edge &f) {
    return e.from.x == f.from.x && e.from.y == f.from.y && e.to.x == f.to.x && e.to.y == f.to.y;
}

bool has_edge(const pod_buffer<polygon_edge> &edges, gltfx_vec2_world a, gltfx_vec2_world b) {
    for (std::size_t i = 0; i < edges.size; ++i) {
        if (same_edge(edges.data[i], polygon_edge{a, b})) {
            return true;
        }
    }
    return false;
}

} // namespace

// Zero-length edges are dropped; the closing edge is kept.
GLINTFX_TEST(polygon_edges_drops_zero_length_and_keeps_closing) {
    const gltfx_vec2_world pts[] = {{0.0, 0.0}, {0.0, 0.0}, {4.0, 0.0}};
    auto edges = build(pts, {});
    count_case(edges.size == 2, "two nonzero edges out of three");
    count_case(has_edge(edges, {0.0, 0.0}, {4.0, 0.0}), "edge 0 -> 4 present");
    count_case(has_edge(edges, {4.0, 0.0}, {0.0, 0.0}), "closing edge 4 -> 0 present");
    release_edges(edges);
    std::println("polygon_edges_test: casos={}", g_cases);
}

// No points: no edge. One point: its closing edge is zero length, so no edge.
GLINTFX_TEST(polygon_edges_empty_and_single_point_give_nothing) {
    auto none = build({}, {});
    count_case(none.size == 0, "no points, no edge");
    const gltfx_vec2_world one[] = {{3.0, 3.0}};
    auto single = build(one, {});
    count_case(single.size == 0, "one point, no edge");
    release_edges(none);
    release_edges(single);
    std::println("polygon_edges_test: casos={}", g_cases);
}

// contour_ends splits the list: each outline closes by itself.
GLINTFX_TEST(polygon_edges_contours_close_each_by_itself) {
    const gltfx_vec2_world pts[] = {{0, 0}, {1, 0}, {0, 1}, {10, 10}, {11, 10}, {10, 11}};
    const std::uint32_t ends[] = {3, 6};
    auto edges = build(pts, ends);
    count_case(edges.size == 6, "two triangles: six edges");
    count_case(has_edge(edges, {0, 1}, {0, 0}), "first outline closes 0,1 -> 0,0");
    count_case(has_edge(edges, {10, 11}, {10, 10}), "second outline closes 10,11 -> 10,10");
    count_case(!has_edge(edges, {0, 1}, {10, 10}), "no edge crosses the two outlines");
    release_edges(edges);
    std::println("polygon_edges_test: casos={}", g_cases);
}

// Two equal ends in a row are an empty outline: accepted, no edge.
GLINTFX_TEST(polygon_edges_empty_outline_between_equal_ends) {
    const gltfx_vec2_world pts[] = {{0, 0}, {1, 0}, {0, 1}, {5, 5}, {6, 5}, {5, 6}};
    const std::uint32_t ends[] = {3, 3, 6};
    auto edges = build(pts, ends);
    count_case(edges.size == 6, "the empty outline adds no edge");
    release_edges(edges);
    std::println("polygon_edges_test: casos={}", g_cases);
}

// Signed zero is written as +0.0.
GLINTFX_TEST(polygon_edges_signed_zero_is_plus_zero) {
    const gltfx_vec2_world pts[] = {{-0.0, -0.0}, {1.0, 0.0}, {0.0, 1.0}};
    auto edges = build(pts, {});
    bool all_plus = true;
    for (std::size_t i = 0; i < edges.size; ++i) {
        all_plus =
            all_plus && !std::signbit(edges.data[i].from.x) && !std::signbit(edges.data[i].from.y);
    }
    count_case(edges.size == 3 && all_plus, "no -0.0 in any edge start");
    release_edges(edges);
    std::println("polygon_edges_test: casos={}", g_cases);
}

// The sorted list does not depend on the order in which the outlines were given.
GLINTFX_TEST(polygon_edges_sorted_order_is_permutation_invariant) {
    const gltfx_vec2_world ab[] = {{0, 0}, {2, 0}, {1, 3}, {5, 1}, {5, 4}, {0, 0}, {2, 0}};
    const gltfx_vec2_world ba[] = {{5, 1}, {5, 4}, {0, 0}, {2, 0}, {0, 0}, {2, 0}, {1, 3}};
    const std::uint32_t ends_ab[] = {3, 7};
    const std::uint32_t ends_ba[] = {4, 7};
    auto first = build(ab, ends_ab);
    auto second = build(ba, ends_ba);
    sort_polygon_edges(first);
    sort_polygon_edges(second);
    bool same = first.size == second.size;
    for (std::size_t i = 0; same && i < first.size; ++i) {
        same = same_edge(first.data[i], second.data[i]);
    }
    count_case(same, "same sorted list for both orders");
    count_case(first.size >= 2, "the list is not trivially empty");
    release_edges(first);
    release_edges(second);
    std::println("polygon_edges_test: casos={}", g_cases);
}

// The order on points is total: a point is never before itself, and of two points exactly one is
// before the other unless they are equal.
GLINTFX_TEST(polygon_edges_point_order_is_total) {
    const gltfx_vec2_world p[] = {{0, 0}, {0, 1}, {1, -1}, {1, 0}, {-2, 5}};
    int cases = 0;
    for (const auto &u : p) {
        for (const auto &v : p) {
            ++cases;
            const bool uv = point_before(u, v);
            const bool vu = point_before(v, u);
            count_case(!(uv && vu), "antisymmetric");
            const bool equal = u.x == v.x && u.y == v.y;
            count_case(equal ? (!uv && !vu) : (uv != vu), "total off equality");
        }
    }
    count_case(cases == 25, "every pair of the five points was checked");
    std::println("polygon_edges_test: casos={}", g_cases);
}

// Edges sharing a left point are ordered by the right point (so the order is a total order).
GLINTFX_TEST(polygon_edges_edge_order_breaks_ties_by_right_point) {
    const polygon_edge e{{0, 0}, {1, 0}};
    const polygon_edge f{{0, 0}, {2, 0}};
    count_case(edge_before(e, f), "shorter right point first");
    count_case(!edge_before(f, e), "not both ways");
    count_case(!edge_before(e, e), "not before itself");
    std::println("polygon_edges_test: casos={}", g_cases);
}

// A failing allocator is refused, not thrown.
GLINTFX_TEST(polygon_edges_allocator_refusal_is_reported) {
    const batch_allocator refuse{[](void *, std::size_t) noexcept -> void * { return nullptr; },
                                 [](void *) noexcept {}};
    pod_buffer<polygon_edge> edges;
    const gltfx_vec2_world pts[] = {{0, 0}, {1, 0}, {0, 1}};
    const bool built = build_polygon_edges(refuse, pts, {}, edges);
    count_case(!built, "a refused growth is reported");
    count_case(edges.size == 0, "the buffer is left empty");
    std::println("polygon_edges_test: casos={}", g_cases);
}
