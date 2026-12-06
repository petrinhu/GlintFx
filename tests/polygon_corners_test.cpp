// SPDX-License-Identifier: AGPL-3.0-or-later
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <optional>
#include <print>
#include <span>
#include <string_view>
#include <vector>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/exact_cross.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_corners.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/polygon_winding.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_corners_test - R2D-FILL-POLYGON, P5c-1 (Emenda 15): the painted corners of the boundary.
// The oracle is brute force and reads the input edges only: around each point the boundary touches,
// the sectors are sorted by an exact comparison of directions, and each sector is painted when the
// fill rule decides its winding (counted on the input edges, at a sample point near the point). The
// corners written by the call must be exactly the painted sectors, each with its two edges.
using glintfx::gltfx_fill_rule;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::boundary_input;
using glintfx::draw2d::boundary_report;
using glintfx::draw2d::boundary_status;
using glintfx::draw2d::corner_report;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::crossing_status;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::ensure_room;
using glintfx::draw2d::exact_cross;
using glintfx::draw2d::fill_boundary;
using glintfx::draw2d::filled_by_rule;
using glintfx::draw2d::filled_corner;
using glintfx::draw2d::filled_edge;
using glintfx::draw2d::find_filled_corners;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::point_before;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::release_filled_corners;
using glintfx::draw2d::release_filled_edges;
using glintfx::draw2d::same_point;

namespace {

constexpr std::size_t k_none = static_cast<std::size_t>(-1);

int g_checks = 0;
std::size_t g_sectors_checked = 0;
std::size_t g_sectors_skipped = 0;
std::size_t g_skip_near = 0;
std::size_t g_skip_cross = 0;

void count_check(bool ok, std::string_view name) {
    ++g_checks;
    if (!ok) {
        std::println("polygon_corners_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// Copies a buffer out; an empty buffer has no block, so it copies nothing.
template <typename T> std::vector<T> copy_of(const pod_buffer<T> &buffer) {
    if (buffer.data == nullptr) {
        return {};
    }
    return std::vector<T>(buffer.data, buffer.data + buffer.size);
}

struct scene {
    std::vector<gltfx_vec2_world> points;
    std::vector<std::uint32_t> ends;
};

void add_contour(scene &s, std::initializer_list<gltfx_vec2_world> pts) {
    for (gltfx_vec2_world p : pts) {
        s.points.push_back(p);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
}

scene square_scene(double x0, double y0, double x1, double y1) {
    scene s;
    add_contour(s, {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}});
    return s;
}

// The input edges and the pieces of a scene, copied out of the sweep's buffers.
struct built {
    std::vector<polygon_edge> edges;
    std::vector<polygon_piece> pieces;
};

bool build_scene(const scene &s, built &out) {
    const batch_allocator alloc = default_batch_allocator();
    pod_buffer<polygon_edge> edges;
    if (!glintfx::draw2d::build_polygon_edges(alloc, s.points, s.ends, edges)) {
        return false;
    }
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const bool ok =
        glintfx::draw2d::split_polygon_edges(alloc, edges, pieces, report) == crossing_status::ok;
    out.edges = copy_of(edges);
    out.pieces = copy_of(pieces);
    alloc.release(edges.data);
    alloc.release(pieces.data);
    return ok;
}

// The boundary of the painted set of a scene, copied out (the call of P5b, as the sweep runs it).
std::vector<filled_edge> boundary_of(const built &b, gltfx_fill_rule rule, bool &ok) {
    pod_buffer<filled_edge> out;
    boundary_report rep{};
    const boundary_input input{std::span<const polygon_piece>{b.pieces.data(), b.pieces.size()},
                               rule};
    ok = fill_boundary(default_batch_allocator(), input, out, rep) == boundary_status::ok;
    std::vector<filled_edge> copy = copy_of(out);
    if (out.data != nullptr) {
        release_filled_edges(default_batch_allocator(), out);
    }
    return copy;
}

struct corner_run {
    boundary_status status = boundary_status::fault;
    std::vector<filled_corner> corners;
    corner_report report{};
};

corner_run run_corners(const std::vector<filled_edge> &edges, const batch_allocator &alloc) {
    pod_buffer<filled_corner> out;
    corner_report rep{};
    corner_run r;
    r.status = find_filled_corners(alloc, std::span<const filled_edge>{edges.data(), edges.size()},
                                   out, rep);
    r.report = rep;
    r.corners = copy_of(out);
    if (out.data != nullptr) {
        release_filled_corners(alloc, out);
    }
    return r;
}

// ---- oracle: brute force over the input edges -----------------------------------------------

int edge_sunday(const polygon_edge &e, gltfx_vec2_world p) {
    if (e.from.y <= p.y) {
        if (e.to.y > p.y && exact_cross(e.from, e.to, e.from, p).sign > 0) {
            return 1;
        }
        return 0;
    }
    if (e.to.y <= p.y && exact_cross(e.from, e.to, e.from, p).sign < 0) {
        return -1;
    }
    return 0;
}

std::int64_t sunday(const std::vector<polygon_edge> &edges, gltfx_vec2_world p) {
    std::int64_t total = 0;
    for (const polygon_edge &e : edges) {
        total += edge_sunday(e, p);
    }
    return total;
}

int sgn(int s) { return s; }

double dist_to_segment(gltfx_vec2_world p, const polygon_edge &e) {
    const double dx = e.to.x - e.from.x;
    const double dy = e.to.y - e.from.y;
    const double len2 = dx * dx + dy * dy;
    double t = 0;
    if (len2 > 0) {
        t = ((p.x - e.from.x) * dx + (p.y - e.from.y) * dy) / len2;
        t = std::clamp(t, 0.0, 1.0);
    }
    const double qx = e.from.x + t * dx - p.x;
    const double qy = e.from.y + t * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

// True when the segment a-b crosses the edge e properly (a strict crossing, no end on the other).
bool properly_crosses(gltfx_vec2_world a, gltfx_vec2_world b, const polygon_edge &e) {
    const int o1 = sgn(exact_cross(a, b, a, e.from).sign);
    const int o2 = sgn(exact_cross(a, b, a, e.to).sign);
    const int o3 = sgn(exact_cross(e.from, e.to, e.from, a).sign);
    const int o4 = sgn(exact_cross(e.from, e.to, e.from, b).sign);
    return o1 * o2 < 0 && o3 * o4 < 0;
}

// A ray of the boundary at a point: the filled edge, and its other end.
struct ray {
    std::uint32_t edge;
    gltfx_vec2_world other;
};

// Half-plane of a direction from v: 0 for angles in [0, pi), 1 for [pi, 2 pi).
int half_of(gltfx_vec2_world v, gltfx_vec2_world p) {
    const double dy = p.y - v.y;
    const double dx = p.x - v.x;
    return (dy > 0 || (dy == 0 && dx > 0)) ? 0 : 1;
}

// Counterclockwise order of two rays from v, by the exact cross product of their directions.
bool ray_less(gltfx_vec2_world v, const ray &a, const ray &b) {
    const int ha = half_of(v, a.other);
    const int hb = half_of(v, b.other);
    if (ha != hb) {
        return ha < hb;
    }
    return exact_cross(v, a.other, v, b.other).sign > 0;
}

// A sample point inside the sector from ray a counterclockwise to ray b, at distance delta from v.
// Returns false when the sample is not clean: a point of an input edge is within 1e-6 of it, or a
// non-incident input edge crosses the segment from v to it.
bool clean_sample(const std::vector<polygon_edge> &split, gltfx_vec2_world v, const ray &a,
                  const ray &b, double delta, gltfx_vec2_world &sample) {
    const double ax = a.other.x - v.x;
    const double ay = a.other.y - v.y;
    const double bx = b.other.x - v.x;
    const double by = b.other.y - v.y;
    double cx = 0;
    double cy = 0;
    if (exact_cross(v, a.other, v, b.other).sign > 0) {
        cx = ax + bx;
        cy = ay + by;
    } else {
        cx = -ay;
        cy = ax;
    }
    const double scale = std::max(std::fabs(cx), std::fabs(cy));
    if (scale == 0) {
        return false;
    }
    sample = {v.x + delta * cx / scale, v.y + delta * cy / scale};
    for (const polygon_edge &e : split) {
        if (dist_to_segment(sample, e) <= 1e-6) {
            ++g_skip_near;
            return false;
        }
        const bool touches = same_point(e.from, v) || same_point(e.to, v);
        if (!touches && properly_crosses(v, sample, e)) {
            ++g_skip_cross;
            return false;
        }
    }
    return true;
}

// The painted state of the sector from a counterclockwise to b, or nullopt when no sample is clean.
std::optional<bool> painted_sector(const std::vector<polygon_edge> &input,
                                   const std::vector<polygon_edge> &split, gltfx_vec2_world v,
                                   const ray &a, const ray &b, gltfx_fill_rule rule) {
    for (int k = 6; k <= 12; ++k) {
        gltfx_vec2_world sample{};
        if (!clean_sample(split, v, a, b, std::ldexp(1.0, -k), sample)) {
            continue;
        }
        return filled_by_rule(sunday(input, sample), rule);
    }
    return std::nullopt;
}

// The distinct points the boundary touches, in point_before order.
std::vector<gltfx_vec2_world> points_of(const std::vector<filled_edge> &edges) {
    std::vector<gltfx_vec2_world> pts;
    for (const filled_edge &e : edges) {
        pts.push_back(e.left);
        pts.push_back(e.right);
    }
    std::sort(pts.begin(), pts.end(), point_before);
    std::vector<gltfx_vec2_world> unique;
    for (gltfx_vec2_world p : pts) {
        if (unique.empty() || !same_point(unique.back(), p)) {
            unique.push_back(p);
        }
    }
    return unique;
}

// The rays of the boundary at v, sorted counterclockwise.
std::vector<ray> rays_at(const std::vector<filled_edge> &edges, gltfx_vec2_world v) {
    std::vector<ray> rays;
    for (std::size_t i = 0; i < edges.size(); ++i) {
        const filled_edge &e = edges[i];
        if (same_point(e.left, v)) {
            rays.push_back({static_cast<std::uint32_t>(i), e.right});
        } else if (same_point(e.right, v)) {
            rays.push_back({static_cast<std::uint32_t>(i), e.left});
        }
    }
    std::sort(rays.begin(), rays.end(),
              [v](const ray &a, const ray &b) { return ray_less(v, a, b); });
    return rays;
}

using pair_of = std::pair<std::uint32_t, std::uint32_t>; // (edge_in, edge_out)

// Checks every point of the boundary: the corners at it are exactly the painted sectors. A sector
// with no clean sample is counted as skipped, and its point is not compared.
std::size_t verify(const std::vector<polygon_edge> &input, const std::vector<polygon_edge> &split,
                   const std::vector<filled_edge> &edges, const std::vector<filled_corner> &corners,
                   gltfx_fill_rule rule, std::string_view name) {
    std::size_t mismatches = 0;
    for (gltfx_vec2_world v : points_of(edges)) {
        const std::vector<ray> rays = rays_at(edges, v);
        std::vector<pair_of> expected;
        bool skipped_here = false;
        for (std::size_t i = 0; i < rays.size(); ++i) {
            const ray &cw = rays[i];
            const ray &ccw = rays[(i + 1) % rays.size()];
            const std::optional<bool> painted = painted_sector(input, split, v, cw, ccw, rule);
            ++g_sectors_checked;
            if (!painted) {
                ++g_sectors_skipped;
                skipped_here = true;
            } else if (*painted) {
                expected.emplace_back(ccw.edge, cw.edge);
            }
        }
        if (skipped_here) {
            continue;
        }
        std::vector<pair_of> actual;
        for (const filled_corner &c : corners) {
            if (same_point(c.at, v)) {
                actual.emplace_back(c.edge_in, c.edge_out);
            }
        }
        std::sort(expected.begin(), expected.end());
        std::sort(actual.begin(), actual.end());
        if (expected != actual) {
            ++mismatches;
            std::println("polygon_corners_test: {} v=({:.17g},{:.17g}) esperado={} obtido={}", name,
                         v.x, v.y, expected.size(), actual.size());
        }
    }
    return mismatches;
}

// The corners are in point_before order of `at`, and every `at` is a point of the boundary.
bool corners_well_formed(const std::vector<filled_edge> &edges,
                         const std::vector<filled_corner> &corners) {
    const std::vector<gltfx_vec2_world> pts = points_of(edges);
    for (std::size_t i = 0; i < corners.size(); ++i) {
        if (i > 0 && point_before(corners[i].at, corners[i - 1].at)) {
            return false;
        }
        const bool known = std::any_of(pts.begin(), pts.end(), [&corners, i](gltfx_vec2_world p) {
            return same_point(p, corners[i].at);
        });
        if (!known) {
            return false;
        }
    }
    return true;
}

// Runs the whole path on a scene under one rule and checks it against the oracle.
void check_scene(std::string_view name, const scene &s, gltfx_fill_rule rule,
                 std::optional<std::size_t> expected_corners) {
    built b;
    count_check(build_scene(s, b), name);
    bool filled_ok = false;
    const std::vector<filled_edge> edges = boundary_of(b, rule, filled_ok);
    count_check(filled_ok, name);
    const corner_run r = run_corners(edges, default_batch_allocator());
    count_check(r.status == boundary_status::ok, name);
    count_check(corners_well_formed(edges, r.corners), name);
    std::vector<polygon_edge> split;
    split.reserve(b.pieces.size());
    for (const polygon_piece &piece : b.pieces) {
        split.push_back(polygon_edge{piece.left, piece.right});
    }
    count_check(verify(b.edges, split, edges, r.corners, rule, name) == 0, name);
    if (expected_corners) {
        count_check(r.corners.size() == *expected_corners, name);
    }
    std::println("polygon_corners_test: {} cantos={} arestas={}", name, r.corners.size(),
                 edges.size());
}

// Random scene with a fixed seed, integer coordinates in [-64, 64], 1 to 3 contours.

// Random scene with fixed seed, integer coordinates in [-64, 64], 1 to 3 contours, self-crossings
// allowed (the same generator shape as polygon_crossings_test).
scene random_scene(std::uint32_t &seed) {
    scene s;
    const auto next = [&seed]() {
        seed = seed * 1103515245u + 12345u;
        return seed >> 8;
    };
    const std::uint32_t contours = 1 + next() % 3;
    for (std::uint32_t c = 0; c < contours; ++c) {
        const std::uint32_t n = 3 + next() % 3;
        for (std::uint32_t i = 0; i < n; ++i) {
            const auto x = static_cast<std::int64_t>(next() % 129) - 64;
            const auto y = static_cast<std::int64_t>(next() % 129) - 64;
            s.points.push_back(gltfx_vec2_world{static_cast<double>(x), static_cast<double>(y)});
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

} // namespace

// 1. The square: four corners, one per vertex.
GLINTFX_TEST(corners_square) {
    check_scene("corners_square_nonzero", square_scene(0, 0, 2, 2), gltfx_fill_rule::nonzero, 4);
    std::println("polygon_corners_test: casos={}", g_checks);
}

// 2. The bowtie: the crossing point has two corners, one for each triangle.
GLINTFX_TEST(corners_bowtie) {
    scene s;
    add_contour(s, {{0, 0}, {2, 2}, {2, 0}, {0, 2}});
    check_scene("corners_bowtie_nonzero", s, gltfx_fill_rule::nonzero, std::nullopt);
    std::println("polygon_corners_test: casos={}", g_checks);
}

// 3. Two holes that touch at a point: the contact point has two corners.
GLINTFX_TEST(corners_pinch_holes) {
    scene s = square_scene(0, 0, 4, 4);
    add_contour(s, {{1, 1}, {2, 1}, {2, 2}, {1, 2}});
    add_contour(s, {{2, 2}, {3, 2}, {3, 3}, {2, 3}});
    check_scene("corners_pinch_holes_nonzero", s, gltfx_fill_rule::nonzero, std::nullopt);
    check_scene("corners_pinch_holes_even_odd", s, gltfx_fill_rule::even_odd, std::nullopt);
    std::println("polygon_corners_test: casos={}", g_checks);
}

// 4. A hole that touches the outer contour at a point.
GLINTFX_TEST(corners_hole_touches_contour) {
    scene s = square_scene(0, 0, 4, 4);
    add_contour(s, {{0, 2}, {2, 1}, {2, 3}});
    check_scene("corners_hole_touches_nonzero", s, gltfx_fill_rule::nonzero, std::nullopt);
    std::println("polygon_corners_test: casos={}", g_checks);
}

// 5. The pentagram in both rules.
GLINTFX_TEST(corners_star_both_rules) {
    scene s;
    add_contour(s, {{0, 8}, {5, -6}, {-8, 3}, {8, 3}, {-5, -6}});
    check_scene("corners_star_nonzero", s, gltfx_fill_rule::nonzero, std::nullopt);
    check_scene("corners_star_even_odd", s, gltfx_fill_rule::even_odd, std::nullopt);
    std::println("polygon_corners_test: casos={}", g_checks);
}

// 6. Collinear vertices are kept: sixteen vertices, one corner each.
GLINTFX_TEST(corners_collinear_kept) {
    scene s;
    add_contour(s, {{0, 0},
                    {1, 0},
                    {2, 0},
                    {3, 0},
                    {4, 0},
                    {4, 1},
                    {4, 2},
                    {4, 3},
                    {4, 4},
                    {3, 4},
                    {2, 4},
                    {1, 4},
                    {0, 4},
                    {0, 3},
                    {0, 2},
                    {0, 1}});
    check_scene("corners_collinear_kept", s, gltfx_fill_rule::nonzero, 16);
    std::println("polygon_corners_test: casos={}", g_checks);
}

// 7. The staircase with vertical sides: every vertex has one painted corner.
GLINTFX_TEST(corners_vertical_steps) {
    scene s;
    std::vector<gltfx_vec2_world> pts = {{0, 0}, {8, 0}, {8, 8}};
    for (int x = 7; x >= 1; --x) {
        pts.push_back({static_cast<double>(x), static_cast<double>(x + 1)});
        pts.push_back({static_cast<double>(x), static_cast<double>(x)});
    }
    pts.push_back({0, 1});
    for (gltfx_vec2_world p : pts) {
        s.points.push_back(p);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    check_scene("corners_vertical_steps", s, gltfx_fill_rule::nonzero, 18);
    std::println("polygon_corners_test: casos={}", g_checks);
}

// 8. Random scenes with fixed seeds, in both rules; the counts are printed.
GLINTFX_TEST(corners_random_oracle) {
    std::size_t scenes = 0;
    for (std::uint32_t seed = 1; seed <= 24; ++seed) {
        std::uint32_t state = seed * 7919u + 12345u;
        const scene s = random_scene(state);
        for (gltfx_fill_rule rule : {gltfx_fill_rule::nonzero, gltfx_fill_rule::even_odd}) {
            check_scene("corners_random_oracle", s, rule, std::nullopt);
            ++scenes;
        }
    }
    std::println(
        "polygon_corners_test: aleatorios cenas={} setores={} puladas={} perto={} cruza={}", scenes,
        g_sectors_checked, g_sectors_skipped, g_skip_near, g_skip_cross);
    count_check(g_sectors_checked > 0, "corners_random_zero_checked");
    count_check(g_sectors_skipped * 10 <= g_sectors_checked, "corners_random_skip_ceiling");
}

namespace {

// The cost families of P5b (the same four shapes), copied from polygon_boundary_test.
std::uint64_t ceil_log2_of(std::uint64_t s) {
    std::uint64_t lg = 0;
    while ((std::uint64_t{1} << lg) < s) {
        ++lg;
    }
    return lg;
}

// The cost families of polygon_crossings_test, copied: the convex chain, the comb, the rings
// (the spiral's), and the thin bands.
// Closed: the parabola's chain from (0,0), and the chord back. The chord lies above the chain, so
// the contour is simple and convex.
std::vector<polygon_edge> convex_chain(std::int64_t n) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(n) + 1);
    for (std::int64_t i = 0; i < n; ++i) {
        list.push_back(
            polygon_edge{{double(i), double(i * i)}, {double(i + 1), double((i + 1) * (i + 1))}});
    }
    list.push_back(polygon_edge{{double(n), double(n * n)}, {0.0, 0.0}});
    return list;
}
// Closed serpentine comb: teeth of height 10 at the even x, a base at y = -1 closing the contour.
std::vector<polygon_edge> comb_teeth(std::int64_t n) {
    std::vector<gltfx_vec2_world> pts = {{0, 0}};
    for (std::int64_t i = 0; i < n; ++i) {
        pts.push_back({double(2 * i), 10.0});
        pts.push_back({double(2 * i + 1), 10.0});
        pts.push_back({double(2 * i + 1), 0.0});
        pts.push_back({double(2 * i + 2), 0.0});
    }
    pts.push_back({double(2 * n), -1.0});
    pts.push_back({0.0, -1.0});
    std::vector<polygon_edge> list;
    list.reserve(pts.size());
    for (std::size_t i = 0; i < pts.size(); ++i) {
        list.push_back(polygon_edge{pts[i], pts[(i + 1) % pts.size()]});
    }
    return list;
}

std::vector<polygon_edge> rings(std::int64_t count) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(4 * count));
    for (std::int64_t k = 1; k <= count; ++k) {
        const auto K = static_cast<double>(k);
        list.push_back(polygon_edge{{-K, -K}, {K, -K}});
        list.push_back(polygon_edge{{K, -K}, {K, K}});
        list.push_back(polygon_edge{{K, K}, {-K, K}});
        list.push_back(polygon_edge{{-K, K}, {-K, -K}});
    }
    return list;
}

std::vector<polygon_edge> bands(std::int64_t count) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(4 * count));
    const double w = 1048576.0; // 2^20
    for (std::int64_t k = 0; k < count; ++k) {
        const double y = static_cast<double>(2 * k);
        list.push_back(polygon_edge{{0, y}, {w, y}});
        list.push_back(polygon_edge{{w, y}, {w, y + 1}});
        list.push_back(polygon_edge{{w, y + 1}, {0, y + 1}});
        list.push_back(polygon_edge{{0, y + 1}, {0, y}});
    }
    return list;
}

// Floor of the angular sort, derived from the scene: Σ (k - 1) over the points, k the edge ends
// that meet there (a sort of k items makes at least k - 1 comparisons).
std::uint64_t angular_floor(const std::vector<filled_edge> &edges) {
    std::uint64_t floor = 0;
    for (gltfx_vec2_world v : points_of(edges)) {
        std::uint64_t k = 0;
        for (const filled_edge &e : edges) {
            k += (same_point(e.left, v) ? 1u : 0u) + (same_point(e.right, v) ? 1u : 0u);
        }
        floor += k > 0 ? k - 1 : 0;
    }
    return floor;
}

// Runs the corners on one family and checks the cost against 32 m ceil(log2(m + 2)), with m the
// number of filled edges, and the floors of the scene.
void check_cost(std::string_view name, const std::vector<polygon_edge> &list, bool must_move) {
    const batch_allocator alloc = default_batch_allocator();
    pod_buffer<polygon_edge> edges;
    for (const polygon_edge &e : list) {
        if (!ensure_room(alloc, edges, 1)) {
            count_check(false, name);
            return;
        }
        edges.data[edges.size++] = e;
    }
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const bool swept =
        glintfx::draw2d::split_polygon_edges(alloc, edges, pieces, report) == crossing_status::ok;
    count_check(swept, name);
    const std::vector<polygon_piece> piece_copy(pieces.data, pieces.data + pieces.size);
    alloc.release(edges.data);
    alloc.release(pieces.data);
    built b;
    b.pieces = piece_copy;
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, gltfx_fill_rule::nonzero, filled_ok);
    count_check(filled_ok, name);
    const corner_run r = run_corners(filled, default_batch_allocator());
    std::println("polygon_corners_test: {} status={} filled={} pieces={} swept={}", name,
                 static_cast<int>(r.status), filled.size(), b.pieces.size(), swept);
    count_check(r.status == boundary_status::ok, name);
    const std::uint64_t m = filled.size();
    const std::uint64_t limit = 32 * m * ceil_log2_of(m + 2);
    const std::uint64_t floor = angular_floor(filled);
    std::println("polygon_corners_test: custo {} m={} custo={} limite={} piso_ordenacao={} "
                 "ordenacao={} predicados={}",
                 name, m, r.report.cost, limit, floor, r.report.sort_steps,
                 r.report.predicate_calls);
    count_check(r.report.cost > 0 && r.report.cost <= limit, name);
    count_check(r.report.sort_steps >= floor, name);
    count_check(r.report.cost == r.report.sort_steps + r.report.predicate_calls, name);
    if (must_move) {
        count_check(floor > 0 && r.report.sort_steps > 0, name);
    }
}

} // namespace

// 9. The cost of the corners stays within 32 m ceil(log2(m + 2)) on the four families, and the
// angular sort does at least the floor of its scene. One case per family, so a failing family does
// not hide the others (the harness stops a case at its first failed check).
GLINTFX_TEST(corners_cost_convex) {
    check_cost("convexo_2^16", convex_chain(65536), false);
    std::println("polygon_corners_test: casos={}", g_checks);
}

GLINTFX_TEST(corners_cost_comb) {
    check_cost("pente_2^14", comb_teeth(16384), false);
    std::println("polygon_corners_test: casos={}", g_checks);
}

GLINTFX_TEST(corners_cost_rings) {
    check_cost("espiral_aneis_2^12", rings(4096), false);
    std::println("polygon_corners_test: casos={}", g_checks);
}

GLINTFX_TEST(corners_cost_bands) {
    check_cost("faixas_2^13", bands(8192), true);
    std::println("polygon_corners_test: casos={}", g_checks);
}

namespace {
// Armed allocator: counts the live blocks and refuses the call number `g_fail_at`.
std::size_t g_live = 0;
std::size_t g_calls = 0;
std::size_t g_fail_at = k_none;

void *counted_reallocate(void *block, std::size_t bytes) noexcept {
    ++g_calls;
    if (g_calls == g_fail_at) {
        return nullptr;
    }
    if (block == nullptr) {
        ++g_live;
    }
    return std::realloc(block, bytes);
}

void counted_release(void *block) noexcept {
    if (block != nullptr) {
        --g_live;
        std::free(block);
    }
}
} // namespace

// 10. Each allocation point is refused in turn: the call answers out_of_memory, leaves its output
// empty, and gives back every block it took (reservations equal releases).
GLINTFX_TEST(corners_out_of_memory) {
    built b;
    count_check(build_scene(square_scene(0, 0, 4, 4), b), "corners_oom_build");
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, gltfx_fill_rule::nonzero, filled_ok);
    count_check(filled_ok, "corners_oom_filled");
    const batch_allocator counted{counted_reallocate, counted_release};
    g_fail_at = k_none;
    g_calls = 0;
    g_live = 0;
    const corner_run whole = run_corners(filled, counted);
    count_check(whole.status == boundary_status::ok, "corners_oom_whole");
    count_check(g_live == 0, "corners_oom_whole_balance");
    const std::size_t points = g_calls;
    std::size_t armed = 0;
    for (std::size_t at = 1; at <= points; ++at) {
        g_fail_at = at;
        g_calls = 0;
        g_live = 0;
        const corner_run r = run_corners(filled, counted);
        count_check(r.status == boundary_status::out_of_memory, "corners_oom_status");
        count_check(r.corners.empty(), "corners_oom_empty");
        count_check(g_live == 0, "corners_oom_balance");
        ++armed;
    }
    g_fail_at = k_none;
    std::println("polygon_corners_test: pontos_armados={} casos={}", armed, g_checks);
    count_check(armed > 0, "corners_oom_points_armed");
}
