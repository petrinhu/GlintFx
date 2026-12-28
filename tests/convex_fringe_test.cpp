// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <print>
#include <vector>

#include "draw2d/convex_fringe.hpp"
#include "draw2d/quad_vertices.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// convex_fringe_test.cpp - R2D-EDGE-SMOOTHING, fatia E1: the band of one anti-aliased edge of a
// closed convex outline, vertex by vertex (auditoria-api-edge-smoothing.md, §2.1 to §2.3, §5a,
// cases 1 to 8). Every expected vertex and triangle is written here by hand, or computed here by a
// closed formula (std::sqrt, std::sin, std::cos) with the sum written beside it; none comes from
// the library and none from tests/harness/curve_oracle.hpp. Tolerance 1e-12.
// Triangles are compared as SETS: each one as an unordered trio of (x, y, coverage), never by the
// order of the indices, which is the library's choice. Each triangle must also have positive area
// (counter-clockwise), and the areas must add up to the area of the outer contour (no hole, no
// overlap). h = 0.5 px.

using glintfx::draw2d::convex_fringe_capacity;
using glintfx::draw2d::fringe_counts;
using glintfx::draw2d::fringe_vertex;
using glintfx::draw2d::pixel_position_wide;
using glintfx::draw2d::write_convex_fringe;

namespace {

constexpr double k_tolerance = 1e-12;
constexpr double k_h = 0.5;

struct vtx {
    double x;
    double y;
    double coverage;
};

struct tri {
    vtx v[3];
};

struct written {
    std::vector<fringe_vertex> vertices;
    std::vector<std::uint32_t> indices;
    fringe_counts counts{};
};

using point = pixel_position_wide;

[[nodiscard]] bool near(double a, double b) { return std::abs(a - b) <= k_tolerance; }

[[nodiscard]] bool same(const vtx &a, const vtx &b) {
    return near(a.x, b.x) && near(a.y, b.y) && near(a.coverage, b.coverage);
}

[[nodiscard]] bool same_tri(const tri &a, const tri &b) {
    static constexpr std::array<std::array<int, 3>, 6> perms{
        {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}}};
    return std::ranges::any_of(perms, [&](const std::array<int, 3> &p) {
        return same(a.v[0], b.v[p[0]]) && same(a.v[1], b.v[p[1]]) && same(a.v[2], b.v[p[2]]);
    });
}

// Twice the signed area of a triangle: positive when counter-clockwise.
[[nodiscard]] double twice_area(const tri &t) {
    return (t.v[1].x - t.v[0].x) * (t.v[2].y - t.v[0].y) -
           (t.v[2].x - t.v[0].x) * (t.v[1].y - t.v[0].y);
}

// Twice the area of a closed polygon, by the shoelace formula over the vertices written by hand.
[[nodiscard]] double twice_area_of(const std::vector<point> &poly) {
    double sum = 0.0;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const point &a = poly[i];
        const point &b = poly[(i + 1) % poly.size()];
        sum += a.x * b.y - b.x * a.y;
    }
    return sum;
}

// Runs the atom with storage of exactly the capacity.
[[nodiscard]] written run(const std::vector<point> &outline) {
    const fringe_counts cap = convex_fringe_capacity(outline.size());
    written w{};
    w.vertices.resize(cap.vertices);
    w.indices.resize(cap.indices);
    w.counts = write_convex_fringe(outline, w.vertices, w.indices);
    w.vertices.resize(w.counts.vertices);
    w.indices.resize(w.counts.indices);
    return w;
}

[[nodiscard]] std::vector<tri> triangles_of(const written &w) {
    std::vector<tri> out;
    for (std::size_t k = 0; k + 2 < w.indices.size(); k += 3) {
        tri t{};
        for (std::size_t j = 0; j < 3; ++j) {
            const fringe_vertex &f = w.vertices[w.indices[k + j]];
            t.v[j] = vtx{f.position.x, f.position.y, f.coverage};
        }
        out.push_back(t);
    }
    return out;
}

[[nodiscard]] bool same_set(const std::vector<tri> &got, const std::vector<tri> &want) {
    if (got.size() != want.size()) {
        return false;
    }
    std::vector<bool> used(got.size(), false);
    for (const tri &w : want) {
        bool found = false;
        for (std::size_t g = 0; g < got.size() && !found; ++g) {
            if (!used[g] && same_tri(got[g], w)) {
                used[g] = true;
                found = true;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool same_vertices(const written &w, const std::vector<vtx> &want) {
    if (w.vertices.size() != want.size()) {
        return false;
    }
    return std::ranges::all_of(want, [&](const vtx &v) {
        return std::ranges::any_of(w.vertices, [&](const fringe_vertex &f) {
            return same(vtx{f.position.x, f.position.y, f.coverage}, v);
        });
    });
}

[[nodiscard]] bool all_counter_clockwise(const std::vector<tri> &tris) {
    return std::ranges::all_of(tris, [](const tri &t) { return twice_area(t) > 0.0; });
}

[[nodiscard]] double total_twice_area(const std::vector<tri> &tris) {
    double sum = 0.0;
    for (const tri &t : tris) {
        sum += twice_area(t);
    }
    return sum;
}

// The rectangle of case 1, counter-clockwise, and its band written by hand.
// Outward unit normal (dy, -dx) / |d| of the edge that starts at poly[i] (counter-clockwise poly).
[[nodiscard]] point outward_normal(const std::vector<point> &poly, std::size_t i) {
    const point &a = poly[i];
    const point &b = poly[(i + 1) % poly.size()];
    const double len = std::hypot(b.x - a.x, b.y - a.y);
    return point{(b.y - a.y) / len, -(b.x - a.x) / len};
}

// The largest signed distance of p outside any edge line (positive outside, negative inside).
[[nodiscard]] double max_outside_distance(const point &p, const std::vector<point> &poly) {
    double worst = -1e300;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const point n = outward_normal(poly, i);
        worst = std::max(worst, n.x * (p.x - poly[i].x) + n.y * (p.y - poly[i].y));
    }
    return worst;
}

// True when p is at a distance in [h, h sqrt 2] outside one of the edges (its own, by the band).
[[nodiscard]] bool in_band_of_some_edge(const point &p, const std::vector<point> &poly) {
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const point n = outward_normal(poly, i);
        const double d = n.x * (p.x - poly[i].x) + n.y * (p.y - poly[i].y);
        if (d >= k_h - k_tolerance && d <= k_h * std::sqrt(2.0) + k_tolerance) {
            return true;
        }
    }
    return false;
}

// Distance from p to the closed polygon: the least distance to one of its segments.
[[nodiscard]] double distance_to_outline(const point &p, const std::vector<point> &poly) {
    double best = 1e300;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const point &a = poly[i];
        const point &b = poly[(i + 1) % poly.size()];
        const double dx = b.x - a.x;
        const double dy = b.y - a.y;
        const double t =
            std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
        best = std::min(best, std::hypot(p.x - (a.x + t * dx), p.y - (a.y + t * dy)));
    }
    return best;
}

[[nodiscard]] std::vector<point> rectangle() {
    return {{8.25, 8.0}, {24.25, 8.0}, {24.25, 24.0}, {8.25, 24.0}};
}

[[nodiscard]] std::vector<vtx> rectangle_vertices() {
    return {{8.75, 8.5, 1.0}, {23.75, 8.5, 1.0}, {23.75, 23.5, 1.0}, {8.75, 23.5, 1.0},
            {7.75, 7.5, 0.0}, {24.75, 7.5, 0.0}, {24.75, 24.5, 0.0}, {7.75, 24.5, 0.0}};
}

[[nodiscard]] std::vector<tri> rectangle_triangles() {
    const vtx i0{8.75, 8.5, 1.0};
    const vtx i1{23.75, 8.5, 1.0};
    const vtx i2{23.75, 23.5, 1.0};
    const vtx i3{8.75, 23.5, 1.0};
    const vtx o0{7.75, 7.5, 0.0};
    const vtx o1{24.75, 7.5, 0.0};
    const vtx o2{24.75, 24.5, 0.0};
    const vtx o3{7.75, 24.5, 0.0};
    return {
        {{i0, i1, i2}}, {{i0, i2, i3}}, // the middle, 2 triangles
        {{i0, i1, o1}}, {{i0, o1, o0}}, // bottom edge
        {{i1, i2, o2}}, {{i1, o2, o1}}, // right edge
        {{i2, i3, o3}}, {{i2, o3, o2}}, // top edge
        {{i3, i0, o0}}, {{i3, o0, o3}}, // left edge
    };
}

} // namespace

GLINTFX_TEST(fringe_of_the_rectangle_is_the_band_written_by_hand) {
    const written w = run(rectangle());
    GLINTFX_CHECK(w.counts.vertices == 8);
    GLINTFX_CHECK(w.counts.indices == 30);
    GLINTFX_CHECK(same_vertices(w, rectangle_vertices()));
    const std::vector<tri> got = triangles_of(w);
    GLINTFX_CHECK(same_set(got, rectangle_triangles()));
    GLINTFX_CHECK(all_counter_clockwise(got));
    // Outer square 17 x 17 = 289, so twice the area is 578.
    GLINTFX_CHECK(near(total_twice_area(got), 2.0 * 289.0));
    std::println("convex_fringe case 1: 8 vertices, 10 triangles, 30 indices checked");
}

GLINTFX_TEST(fringe_of_the_rectangle_in_reverse_order_is_the_same_set) {
    // The four corners of case 1, in the opposite order (case 1b).
    const std::vector<point> reversed = {{8.25, 24.0}, {24.25, 24.0}, {24.25, 8.0}, {8.25, 8.0}};
    const written w = run(reversed);
    GLINTFX_CHECK(same_vertices(w, rectangle_vertices()));
    GLINTFX_CHECK(same_set(triangles_of(w), rectangle_triangles()));
    std::println("convex_fringe case 1b: reversed corners, same set checked");
}

GLINTFX_TEST(fringe_of_the_thin_triangle_collapses_to_its_centre) {
    // Case 2: the incentre at the origin, vertices 0.8 away; inscribed radius 0.4 < h.
    const double s3 = std::sqrt(3.0);
    const std::vector<point> tri_outline = {{0.0, 0.8}, {-0.4 * s3, -0.4}, {0.4 * s3, -0.4}};
    const written w = run(tri_outline);
    GLINTFX_CHECK(w.counts.vertices == 7);
    GLINTFX_CHECK(w.counts.indices == 18);
    const std::vector<vtx> want_vertices = {
        {0.0, 0.0, 0.8},
        {-s3 / 2.0, -1.0, 0.0},
        {s3 / 2.0, -1.0, 0.0},
        {3.0 * s3 / 4.0, -0.25, 0.0},
        {s3 / 4.0, 1.25, 0.0},
        {-s3 / 4.0, 1.25, 0.0},
        {-3.0 * s3 / 4.0, -0.25, 0.0},
    };
    GLINTFX_CHECK(same_vertices(w, want_vertices));
    const vtx c{0.0, 0.0, 0.8};
    const std::vector<tri> want = {
        {{c, {-s3 / 2.0, -1.0, 0.0}, {s3 / 2.0, -1.0, 0.0}}},
        {{c, {3.0 * s3 / 4.0, -0.25, 0.0}, {s3 / 4.0, 1.25, 0.0}}},
        {{c, {-s3 / 4.0, 1.25, 0.0}, {-3.0 * s3 / 4.0, -0.25, 0.0}}},
        {{c, {s3 / 2.0, -1.0, 0.0}, {3.0 * s3 / 4.0, -0.25, 0.0}}},
        {{c, {s3 / 4.0, 1.25, 0.0}, {-s3 / 4.0, 1.25, 0.0}}},
        {{c, {-3.0 * s3 / 4.0, -0.25, 0.0}, {-s3 / 2.0, -1.0, 0.0}}},
    };
    const std::vector<tri> got = triangles_of(w);
    GLINTFX_CHECK(same_set(got, want));
    GLINTFX_CHECK(all_counter_clockwise(got));
    // Area 3 sqrt(3)/2 + 3 * 5 sqrt(3)/16 = 39 sqrt(3)/16, twice over for twice_area.
    GLINTFX_CHECK(near(total_twice_area(got), 2.0 * 39.0 * s3 / 16.0));
    std::println("convex_fringe case 2: 7 vertices, 6 triangles checked");
}

GLINTFX_TEST(fringe_of_the_square_with_a_cut_corner_drops_the_short_edge) {
    // Case 3: the square 0..10 with the corner (10, 10) cut to (10, 9.9) and (9.9, 10).
    const std::vector<point> cut = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 9.9}, {9.9, 10.0}, {0.0, 10.0}};
    const double k = (std::sqrt(2.0) - 1.0) / 2.0;
    const written w = run(cut);
    GLINTFX_CHECK(w.counts.vertices == 9);
    GLINTFX_CHECK(w.counts.indices == 33);
    const vtx a{0.5, 0.5, 1.0};
    const vtx b{9.5, 0.5, 1.0};
    const vtx c{9.5, 9.5, 1.0};
    const vtx d{0.5, 9.5, 1.0};
    const vtx o0{-0.5, -0.5, 0.0};
    const vtx o1{10.5, -0.5, 0.0};
    const vtx o2{10.5, 9.9 + k, 0.0};
    const vtx o3{9.9 + k, 10.5, 0.0};
    const vtx o4{-0.5, 10.5, 0.0};
    GLINTFX_CHECK(same_vertices(w, {a, b, c, d, o0, o1, o2, o3, o4}));
    const std::vector<tri> want = {
        {{a, b, c}},   {{a, c, d}},   // the middle, 2 triangles
        {{a, b, o1}},  {{a, o1, o0}}, // bottom, 2
        {{b, c, o2}},  {{b, o2, o1}}, // right, 2
        {{c, o2, o3}},                // the short edge, 1, with the point (9.5, 9.5)
        {{c, d, o4}},  {{c, o4, o3}}, // top, 2
        {{d, a, o0}},  {{d, o0, o4}}, // left, 2
    };
    const std::vector<tri> got = triangles_of(w);
    GLINTFX_CHECK(same_set(got, want));
    GLINTFX_CHECK(all_counter_clockwise(got));
    const std::vector<point> outer = {
        {-0.5, -0.5}, {10.5, -0.5}, {10.5, 9.9 + k}, {9.9 + k, 10.5}, {-0.5, 10.5}};
    GLINTFX_CHECK(near(total_twice_area(got), twice_area_of(outer)));
    std::println("convex_fringe case 3: 9 vertices, 11 triangles checked");
}

GLINTFX_TEST(fringe_of_the_ten_degree_spike_has_chamfers_and_bounded_outer_vertices) {
    // Case 4: the spike A=(0,0), B=20(cos 5, -sin 5), C=20(cos 5, sin 5), counter-clockwise.
    const double c5 = std::cos(std::numbers::pi / 36.0);
    const double s5 = std::sin(std::numbers::pi / 36.0);
    const point pa{0.0, 0.0};
    const point pb{20.0 * c5, -20.0 * s5};
    const point pc{20.0 * c5, 20.0 * s5};
    const written w = run({pa, pb, pc});
    GLINTFX_CHECK(w.counts.vertices == 9);
    GLINTFX_CHECK(w.counts.indices == 30);
    // Edge normals by the formula (dy, -dx) / |d|: AB, BC and CA. Outer points are v + h n.
    const point n_ab{-s5, -c5};
    const point n_bc{1.0, 0.0};
    const point n_ca{-s5, c5};
    const auto offset = [](const point &p, const point &n) {
        return point{p.x + k_h * n.x, p.y + k_h * n.y};
    };
    const point e_ab_a = offset(pa, n_ab);
    const point e_ab_b = offset(pb, n_ab);
    const point e_bc_b = offset(pb, n_bc);
    const point e_bc_c = offset(pc, n_bc);
    const point e_ca_c = offset(pc, n_ca);
    const point e_ca_a = offset(pa, n_ca);
    // Incentre I = (a A + b B + c C) / (a + b + c), with a = |BC| = 40 sin 5, b = |CA| = c = 20.
    const double sum = 40.0 * s5 + 40.0;
    const point incentre{(20.0 * pb.x + 20.0 * pc.x) / sum, 0.0};
    // Inscribed radius 2 * area / perimeter, area = 400 sin 5 cos 5, perimeter = 40 + 40 sin 5.
    const double r = 2.0 * (400.0 * s5 * c5) / (40.0 + 40.0 * s5);
    const double shrink = (r - k_h) / r;
    const auto inner = [&](const point &v) {
        return vtx{incentre.x + (v.x - incentre.x) * shrink,
                   incentre.y + (v.y - incentre.y) * shrink, 1.0};
    };
    const vtx ia = inner(pa);
    const vtx ib = inner(pb);
    const vtx ic = inner(pc);
    std::vector<vtx> want_vertices = {ia, ib, ic};
    for (const point &p : {e_ab_a, e_ab_b, e_bc_b, e_bc_c, e_ca_c, e_ca_a}) {
        want_vertices.push_back(vtx{p.x, p.y, 0.0});
    }
    GLINTFX_CHECK(same_vertices(w, want_vertices));
    const vtx eab_a{e_ab_a.x, e_ab_a.y, 0.0};
    const vtx eab_b{e_ab_b.x, e_ab_b.y, 0.0};
    const vtx ebc_b{e_bc_b.x, e_bc_b.y, 0.0};
    const vtx ebc_c{e_bc_c.x, e_bc_c.y, 0.0};
    const vtx eca_c{e_ca_c.x, e_ca_c.y, 0.0};
    const vtx eca_a{e_ca_a.x, e_ca_a.y, 0.0};
    const std::vector<tri> want = {
        {{ia, ib, ic}},                             // the middle, 1 triangle
        {{ia, ib, eab_b}},    {{ia, eab_b, eab_a}}, // edge AB
        {{ib, ic, ebc_c}},    {{ib, ebc_c, ebc_b}}, // edge BC
        {{ic, ia, eca_a}},    {{ic, eca_a, eca_c}}, // edge CA
        {{ib, eab_b, ebc_b}},                       // chamfer at B
        {{ic, ebc_c, eca_c}},                       // chamfer at C
        {{ia, eca_a, eab_a}},                       // chamfer at A
    };
    const std::vector<tri> got = triangles_of(w);
    GLINTFX_CHECK(same_set(got, want));
    GLINTFX_CHECK(all_counter_clockwise(got));
    // Invariant: no outer vertex is farther than h sqrt(2) from the outline (the mitre at the tip
    // would be h / sin 5 deg, about 5.74 px).
    const std::vector<point> spike = {pa, pb, pc};
    const double limit = k_h * std::sqrt(2.0);
    for (const fringe_vertex &f : w.vertices) {
        if (f.coverage == 0.0) {
            GLINTFX_CHECK(distance_to_outline(f.position, spike) <= limit + k_tolerance);
        }
    }
    std::println("convex_fringe case 4: 9 vertices, 10 triangles, chamfer invariant checked");
}

GLINTFX_TEST(fringe_of_the_ellipse_keeps_its_invariants) {
    // Case 5: 64 points (20 cos t, 3 sin t), generated here. Invariants only, computed here.
    std::vector<point> ellipse;
    for (std::size_t k = 0; k < 64; ++k) {
        const double t = 2.0 * std::numbers::pi * static_cast<double>(k) / 64.0;
        ellipse.push_back(point{20.0 * std::cos(t), 3.0 * std::sin(t)});
    }
    const written w = run(ellipse);
    const std::vector<tri> got = triangles_of(w);
    GLINTFX_CHECK(!got.empty());
    GLINTFX_CHECK(all_counter_clockwise(got));
    for (const fringe_vertex &f : w.vertices) {
        if (f.coverage == 1.0) {
            // Inside every edge by at least h.
            GLINTFX_CHECK(max_outside_distance(f.position, ellipse) <= -k_h + k_tolerance);
        } else {
            // Outside or on every edge, and at a distance in [h, h sqrt 2] from its own edge.
            GLINTFX_CHECK(max_outside_distance(f.position, ellipse) >= -k_tolerance);
            GLINTFX_CHECK(in_band_of_some_edge(f.position, ellipse));
        }
    }
    // Area: the outer contour is the ellipse with each vertex pushed out along the mitre
    // h (n_a + n_b) / (1 + n_a . n_b), built here from the points by hand.
    std::vector<point> outer;
    for (std::size_t k = 0; k < ellipse.size(); ++k) {
        const point n_a = outward_normal(ellipse, (k + ellipse.size() - 1) % ellipse.size());
        const point n_b = outward_normal(ellipse, k);
        const double dot = n_a.x * n_b.x + n_a.y * n_b.y;
        outer.push_back(point{ellipse[k].x + k_h * (n_a.x + n_b.x) / (1.0 + dot),
                              ellipse[k].y + k_h * (n_a.y + n_b.y) / (1.0 + dot)});
    }
    GLINTFX_CHECK(near(total_twice_area(got), twice_area_of(outer)));
    std::println("convex_fringe case 5: {} triangles, invariants and area checked", got.size());
}

GLINTFX_TEST(fringe_of_an_outline_of_zero_area_writes_nothing) {
    // Case 6.
    const std::vector<point> flat = {{0.0, 0.0}, {5.0, 0.0}, {10.0, 0.0}};
    std::vector<fringe_vertex> vertices(convex_fringe_capacity(flat.size()).vertices);
    std::vector<std::uint32_t> indices(convex_fringe_capacity(flat.size()).indices, 7U);
    const fringe_counts counts = write_convex_fringe(flat, vertices, indices);
    GLINTFX_CHECK(counts.vertices == 0);
    GLINTFX_CHECK(counts.indices == 0);
    std::println("convex_fringe case 6: zero-area outline writes nothing, checked");
}

GLINTFX_TEST(fringe_of_a_repeated_point_is_the_rectangle_again) {
    // Case 7: the rectangle of case 1 with its second point repeated.
    const std::vector<point> repeated = {
        {8.25, 8.0}, {24.25, 8.0}, {24.25, 8.0}, {24.25, 24.0}, {8.25, 24.0}};
    const written w = run(repeated);
    GLINTFX_CHECK(same_set(triangles_of(w), rectangle_triangles()));
    GLINTFX_CHECK(same_vertices(w, rectangle_vertices()));
    std::println("convex_fringe case 7: repeated point, same set checked");
}

GLINTFX_TEST(fringe_into_storage_one_short_writes_nothing_and_keeps_the_span) {
    // Case 8: the rectangle, with a vertex span one short of the capacity.
    const fringe_counts cap = convex_fringe_capacity(4);
    std::vector<fringe_vertex> vertices(cap.vertices - 1, fringe_vertex{{-7.0, -7.0}, -7.0});
    std::vector<std::uint32_t> indices(cap.indices, 9U);
    const fringe_counts counts = write_convex_fringe(rectangle(), vertices, indices);
    GLINTFX_CHECK(counts.vertices == 0);
    GLINTFX_CHECK(counts.indices == 0);
    GLINTFX_CHECK(std::ranges::all_of(vertices, [](const fringe_vertex &f) {
        return f.position.x == -7.0 && f.position.y == -7.0 && f.coverage == -7.0;
    }));
    std::println("convex_fringe case 8: short storage writes nothing, checked");
}

GLINTFX_TEST(fringe_of_the_thin_rectangle_is_faint_and_never_turned_inside_out) {
    // A rectangle 10 x 0.6 px: inscribed radius r = 0.3 < h, so the outline grows by h - r = 0.2
    // and the interior collapses to the segment (0.3; 0.3) - (9.7; 0.3) with coverage r / h = 0.6.
    // The exterior is the grown rectangle pushed out by h: 11.4 x 2.0 = 22.8, with mitres.
    const std::vector<point> thin = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 0.6}, {0.0, 0.6}};
    const written w = run(thin);
    GLINTFX_CHECK(w.counts.vertices == 6);
    GLINTFX_CHECK(w.counts.indices == 18);
    const vtx a{0.3, 0.3, 0.6};
    const vtx b{9.7, 0.3, 0.6};
    const vtx ea{-0.7, -0.7, 0.0};
    const vtx eb{10.7, -0.7, 0.0};
    const vtx ec{10.7, 1.3, 0.0};
    const vtx ed{-0.7, 1.3, 0.0};
    GLINTFX_CHECK(same_vertices(w, {a, b, ea, eb, ec, ed}));
    const std::vector<tri> got = triangles_of(w);
    GLINTFX_CHECK(all_counter_clockwise(got));
    GLINTFX_CHECK(near(total_twice_area(got), 2.0 * 22.8));
    std::println("convex_fringe case thin: 6 vertices, 6 triangles, faint and area checked");
}

// R2D-EDGE-SMOOTHING E1, round 2 (parecer-cto.md, F1 and F2): the 200 px square used to hang the
// fringe (the bisection ran on every shape). RED (timeout) before the fix. A square of this size is
// not a fine shape, so its band is the inset at half a pixel and the outer square at half a pixel.
GLINTFX_TEST(fringe_of_the_200_square_is_eight_vertices_and_terminates) {
    const std::vector<point> square = {{0.0, 0.0}, {200.0, 0.0}, {200.0, 200.0}, {0.0, 200.0}};
    const written w = run(square);
    GLINTFX_CHECK(w.counts.vertices == 8);
    GLINTFX_CHECK(w.counts.indices == 30);
    GLINTFX_CHECK(
        same_vertices(w, {vtx{0.5, 0.5, 1.0}, vtx{199.5, 0.5, 1.0}, vtx{199.5, 199.5, 1.0},
                          vtx{0.5, 199.5, 1.0}, vtx{-0.5, -0.5, 0.0}, vtx{200.5, -0.5, 0.0},
                          vtx{200.5, 200.5, 0.0}, vtx{-0.5, 200.5, 0.0}}));
    std::println("convex_fringe: 200 px square terminates with 8 vertices");
}

// R2D-EDGE-SMOOTHING E1, round 3 (parecer-cto.md, D1): a regular polygon of radius 0.3 px has area,
// so its band must write vertices. In round 2 it wrote nothing for n = 8 and for n = 64. RED before
// the fix. The interior collapses to a point of coverage r / h, where r = R cos(pi / n) is the
// inscribed radius of the regular polygon (a closed formula, written here).
GLINTFX_TEST(fringe_of_a_small_regular_polygon_is_not_lost) {
    constexpr double radius = 0.3;
    // Centred at the origin and far from it: the far centres are where the margin below the
    // inscribed radius is lost in rounding, so they are the cases that must not disappear.
    const std::array<point, 3> centres{point{0.0, 0.0}, point{100.0, 50.0}, point{1000.0, -700.0}};
    for (const point &c : centres) {
        for (const std::size_t n : {std::size_t{8}, std::size_t{64}}) {
            std::vector<point> poly;
            for (std::size_t k = 0; k < n; ++k) {
                const double angle =
                    2.0 * std::numbers::pi * static_cast<double>(k) / static_cast<double>(n);
                poly.push_back(
                    point{c.x + radius * std::cos(angle), c.y + radius * std::sin(angle)});
            }
            const written w = run(poly);
            GLINTFX_CHECK(w.counts.vertices > 0);
            GLINTFX_CHECK(w.counts.indices > 0);
            if (w.counts.indices == 0) {
                continue;
            }
            GLINTFX_CHECK(all_counter_clockwise(triangles_of(w)));
            const double inscribed = radius * std::cos(std::numbers::pi / static_cast<double>(n));
            const double expected_coverage = inscribed / k_h;
            const bool has_interior = std::ranges::any_of(w.vertices, [&](const fringe_vertex &f) {
                return std::abs(f.coverage - expected_coverage) <= 1e-9;
            });
            GLINTFX_CHECK(has_interior);
        }
    }
    std::println("convex_fringe: regular polygons of radius 0.3 px keep their band, checked");
}

// R2D-EDGE-SMOOTHING E1, round 3 (parecer-cto.md, adendo 21:58): the far cell that the margin fix
// left empty. A square of radius 0.02 px centred at (4e6; 2.8e6) has area, so its band must write a
// point of coverage r / h, with r = R cos(pi / 4) (a closed formula). The tolerance is 1e-6 because
// the coordinates are 4e6 px, whose rounding is about 1e-9 px. RED before the fix.
GLINTFX_TEST(fringe_of_a_regular_quad_four_million_px_away_is_not_lost) {
    constexpr double radius = 0.02;
    const point centre{4.0e6, 2.8e6};
    std::vector<point> quad;
    for (std::size_t k = 0; k < 4; ++k) {
        const double angle = 2.0 * std::numbers::pi * static_cast<double>(k) / 4.0;
        quad.push_back(
            point{centre.x + radius * std::cos(angle), centre.y + radius * std::sin(angle)});
    }
    const written w = run(quad);
    GLINTFX_CHECK(w.counts.vertices > 0);
    GLINTFX_CHECK(w.counts.indices > 0);
    if (w.counts.indices > 0) {
        const double expected_coverage = radius * std::cos(std::numbers::pi / 4.0) / k_h;
        const bool has_interior = std::ranges::any_of(w.vertices, [&](const fringe_vertex &f) {
            return std::abs(f.coverage - expected_coverage) <= 1e-6;
        });
        GLINTFX_CHECK(has_interior);
    }
    std::println("convex_fringe: regular quad 4e6 px from the origin keeps its band, checked");
}

// R2D-EDGE-SMOOTHING E1, round 3 fix (review of commit d7efd342): the area was measured before the
// size guard, so an empty outline read outline[0] out of bounds. An empty outline must write
// nothing, as an outline with fewer than three points does. RED before the fix (read out of bounds,
// or a crash).
GLINTFX_TEST(empty_outline_writes_nothing_as_a_short_one_does) {
    const std::vector<point> none;
    const std::vector<point> two = {{0.0, 0.0}, {1.0, 0.0}};
    std::vector<fringe_vertex> vertices(64);
    std::vector<std::uint32_t> indices(64, 7U);
    const fringe_counts empty = write_convex_fringe(none, vertices, indices);
    const fringe_counts short_one = write_convex_fringe(two, vertices, indices);
    GLINTFX_CHECK(empty.vertices == 0);
    GLINTFX_CHECK(empty.indices == 0);
    GLINTFX_CHECK(empty.vertices == short_one.vertices);
    GLINTFX_CHECK(empty.indices == short_one.indices);
    std::println("convex_fringe: empty outline writes nothing, checked");
}

// R2D-EDGE-SMOOTHING E1, round 3 (parecer-cto-r3.md, N2): the repair of a parallel corner. The
// square of radius 0.02 px at (4e6; 2.8e6) has one interior vertex and five vertices in all (four
// exterior, one interior). Without the repair it has two interior vertices and six in all. RED
// without the repair.
GLINTFX_TEST(fringe_of_the_far_square_has_one_interior_vertex) {
    constexpr double radius = 0.02;
    const point centre{4.0e6, 2.8e6};
    std::vector<point> square;
    for (std::size_t k = 0; k < 4; ++k) {
        const double angle = 2.0 * std::numbers::pi * static_cast<double>(k) / 4.0;
        square.push_back(
            point{centre.x + radius * std::cos(angle), centre.y + radius * std::sin(angle)});
    }
    const written w = run(square);
    GLINTFX_CHECK(w.counts.vertices == 5);
    const auto interior =
        std::ranges::count_if(w.vertices, [](const fringe_vertex &f) { return f.coverage > 0.0; });
    GLINTFX_CHECK(interior == 1);
    std::println("convex_fringe: far square has one interior vertex, checked");
}

// EDGE-FRINGE-FAR-WINDING (TODO.md, N3 of the CTO's third round): a closed outline of 257 points,
// far from the origin, must keep every band triangle counter-clockwise. The sweep crosses three
// distances (1e3 px is the control; 1e5 and 1e6 px are where the rounding shows) and three radii.
// The failure reports how many triangles came out inverted. RED before the fix.
GLINTFX_TEST(fringe_of_a_257_gon_far_from_the_origin_is_never_turned_inside_out) {
    constexpr std::size_t sides = 257;
    const std::array<double, 3> distances{1.0e3, 1.0e5, 1.0e6};
    const std::array<double, 5> radii{0.05, 0.3, 1.0, 5.0, 50.0};
    for (const double distance : distances) {
        for (const double radius : radii) {
            const point centre{distance, 0.5 * distance};
            std::vector<point> poly;
            for (std::size_t k = 0; k < sides; ++k) {
                const double angle =
                    2.0 * std::numbers::pi * static_cast<double>(k) / static_cast<double>(sides);
                poly.push_back(point{centre.x + radius * std::cos(angle),
                                     centre.y + radius * std::sin(angle)});
            }
            const written w = run(poly);
            GLINTFX_CHECK(w.counts.indices > 0);
            const std::vector<tri> got = triangles_of(w);
            const auto inverted =
                std::ranges::count_if(got, [](const tri &t) { return twice_area(t) <= 0.0; });
            std::println("convex_fringe: 257-gon at {} px, radius {} px: {} inverted of {}",
                         distance, radius, inverted, got.size());
            GLINTFX_CHECK(inverted == 0);
        }
    }
    std::println(
        "convex_fringe: 257-gon far from the origin keeps every triangle counter-clockwise");
}

// EDGE-FRINGE-FAR-WINDING, second round: the regular 257-gon above is not enough. A convex outline
// of irregular spacing, 257 to 368 points, far from the origin, must keep every band triangle
// counter-clockwise, whichever way the input runs. The sweep is deterministic: a fixed-seed
// xorshift64, the same one as the review probe, with no <random>. Each polygon has its points on
// a circle at sorted random angles (so neighbours can be very close), a radius from about 0.03 to
// 10 px on a log scale, and a centre at 1e5 or 1e6 px. Every third polygon is given clockwise.
// Iteration 215 (368 points, radius 0.315 px, 1e5 px) is the case the review found inverted: one
// triangle with twice the area -5.18e-6 px^2. RED before the fix.
namespace {

[[nodiscard]] std::uint64_t xorshift_next(std::uint64_t &state) noexcept {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

[[nodiscard]] double xorshift_unit(std::uint64_t &state) noexcept {
    return static_cast<double>(xorshift_next(state) >> 11) * 0x1.0p-53;
}

} // namespace

GLINTFX_TEST(fringe_of_irregular_convex_polygons_far_from_the_origin_is_never_turned_inside_out) {
    constexpr std::size_t polygons = 400;
    std::uint64_t state = 88172645463325252ULL;
    std::size_t inverted_total = 0;
    std::size_t triangles_total = 0;
    for (std::size_t it = 0; it < polygons; ++it) {
        const std::size_t sides = 257 + (it % 4) * 37;
        const double distance = (it % 2) != 0 ? 1.0e5 : 1.0e6;
        const double radius = std::pow(10.0, -1.5 + 2.5 * xorshift_unit(state));
        std::vector<double> angles(sides);
        for (double &angle : angles) {
            angle = 2.0 * std::numbers::pi * xorshift_unit(state);
        }
        std::ranges::sort(angles);
        std::vector<point> poly;
        poly.reserve(sides);
        for (const double angle : angles) {
            poly.push_back(point{distance + radius * std::cos(angle),
                                 0.5 * distance + radius * std::sin(angle)});
        }
        if (it % 3 == 0) {
            std::ranges::reverse(poly);
        }
        const written w = run(poly);
        GLINTFX_CHECK(w.counts.indices > 0);
        const std::vector<tri> got = triangles_of(w);
        const auto inverted = static_cast<std::size_t>(
            std::ranges::count_if(got, [](const tri &t) { return twice_area(t) <= 0.0; }));
        if (inverted != 0) {
            std::println("convex_fringe: it {}: {} sides at {} px, radius {} px: {} inverted of {}",
                         it, sides, distance, radius, inverted, got.size());
        }
        inverted_total += inverted;
        triangles_total += got.size();
    }
    std::println("convex_fringe: irregular convex sweep: {} inverted of {} triangles",
                 inverted_total, triangles_total);
    GLINTFX_CHECK(inverted_total == 0);
}

// EDGE-FRINGE-FAR-WINDING, the second cited case: 1500 polygons of 257 to 456 points with radius
// 10^(-1.3 + 2.6 u) at 1e6 px, drawn from the same xorshift64 as the sweep above, with the seed
// reset per distance as in the review's second probe. On origin/main one of them inverts (2.5e-4
// px^2 in twice the area). RED before the fix.
GLINTFX_TEST(fringe_of_random_convex_polygons_a_million_px_away_is_never_turned_inside_out) {
    constexpr std::size_t polygons = 1500;
    const double distance = 1.0e6;
    std::uint64_t state = 88172645463325252ULL;
    std::size_t inverted_total = 0;
    for (std::size_t it = 0; it < polygons; ++it) {
        const std::size_t sides = 257 + static_cast<std::size_t>(xorshift_unit(state) * 200.0);
        const double radius = std::pow(10.0, -1.3 + 2.6 * xorshift_unit(state));
        std::vector<double> angles(sides);
        for (double &angle : angles) {
            angle = 2.0 * std::numbers::pi * xorshift_unit(state);
        }
        std::ranges::sort(angles);
        std::vector<point> poly;
        poly.reserve(sides);
        for (const double angle : angles) {
            poly.push_back(point{distance + radius * std::cos(angle),
                                 0.5 * distance + radius * std::sin(angle)});
        }
        const written w = run(poly);
        GLINTFX_CHECK(w.counts.indices > 0);
        const std::vector<tri> got = triangles_of(w);
        const auto inverted = static_cast<std::size_t>(
            std::ranges::count_if(got, [](const tri &t) { return twice_area(t) <= 0.0; }));
        if (inverted != 0) {
            std::println("convex_fringe: probe2 case {}: {} sides, radius {} px: {} inverted", it,
                         sides, radius, inverted);
        }
        inverted_total += inverted;
    }
    std::println("convex_fringe: random convex polygons at 1e6 px: {} inverted", inverted_total);
    GLINTFX_CHECK(inverted_total == 0);
}
