// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <optional>
#include <print>
#include <set>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/exact_cross.hpp"
#include "draw2d/monotone_triangles.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_corners.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_monotone.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/polygon_winding.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// monotone_triangles_test - R2D-FILL-POLYGON, P6 (Emenda 18): the triangulation of the regions.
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
using glintfx::draw2d::exact_cross;
using glintfx::draw2d::fill_boundary;
using glintfx::draw2d::filled_by_rule;
using glintfx::draw2d::filled_corner;
using glintfx::draw2d::filled_edge;
using glintfx::draw2d::find_filled_corners;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::release_filled_corners;
using glintfx::draw2d::release_filled_edges;

namespace {

constexpr std::size_t k_none = static_cast<std::size_t>(-1);

int g_checks = 0;

void count_check(bool ok, std::string_view name) {
    ++g_checks;
    if (!ok) {
        std::println("polygon_monotone_test: FALHOU {}", name);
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

// A ray of the boundary at a point: the filled edge, and its other end.
struct ray {
    std::uint32_t edge;
    gltfx_vec2_world other;
};

// Half-plane of a direction from v: 0 for angles in [0, pi), 1 for [pi, 2 pi).

// Counterclockwise order of two rays from v, by the exact cross product of their directions.

// A sample point inside the sector from ray a counterclockwise to ray b, at distance delta from v.
// Returns false when the sample is not clean: a point of an input edge is within 1e-6 of it, or a
// non-incident input edge crosses the segment from v to it.

// The painted state of the sector from a counterclockwise to b, or nullopt when no sample is clean.

// The distinct points the boundary touches, in point_before order.

// The rays of the boundary at v, sorted counterclockwise.

using pair_of = std::pair<std::uint32_t, std::uint32_t>; // (edge_in, edge_out)

// Checks every point of the boundary: the corners at it are exactly the painted sectors. A sector
// with no clean sample is counted as skipped, and its point is not compared.

// The corners are in point_before order of `at`, and every `at` is a point of the boundary.

// Runs the whole path on a scene under one rule and checks it against the oracle.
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

// The cost families of P5b (the same four shapes), copied from polygon_boundary_test.

// The cost families of polygon_crossings_test, copied: the convex chain, the comb, the rings
// (the spiral's), and the thin bands.
// Closed: the parabola's chain from (0,0), and the chord back. The chord lies above the chain, so
// the contour is simple and convex.
static std::vector<polygon_edge> convex_chain(std::int64_t n) {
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
static std::vector<polygon_edge> comb_teeth(std::int64_t n) {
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

static std::vector<polygon_edge> rings(std::int64_t count) {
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

static std::vector<polygon_edge> bands(std::int64_t count) {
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

namespace {

using glintfx::draw2d::monotone_chain;
using glintfx::draw2d::monotone_input;
using glintfx::draw2d::monotone_point;
using glintfx::draw2d::monotone_report;
using glintfx::draw2d::monotone_set;
using glintfx::draw2d::partition_monotone;
using glintfx::draw2d::release_monotone_set;

// The regions of one call, copied out of the set.
struct regions_run {
    boundary_status status = boundary_status::fault;
    std::vector<std::vector<monotone_point>> regions;
    monotone_report report{};
};

// The counterclockwise polygon of a region: the lower chain left to right, then the upper chain
// right to left.
std::vector<gltfx_vec2_world> cycle_of(const std::vector<monotone_point> &region) {
    std::vector<gltfx_vec2_world> cycle;
    if (region.empty()) {
        return cycle;
    }
    cycle.push_back(region.front().at);
    for (std::size_t i = 1; i + 1 < region.size(); ++i) {
        if (region[i].chain == monotone_chain::lower) {
            cycle.push_back(region[i].at);
        }
    }
    cycle.push_back(region.back().at);
    for (std::size_t i = region.size() - 1; i-- > 1;) {
        if (region[i].chain == monotone_chain::upper) {
            cycle.push_back(region[i].at);
        }
    }
    return cycle;
}

std::vector<polygon_edge> sides_of(const std::vector<gltfx_vec2_world> &cycle) {
    std::vector<polygon_edge> sides;
    sides.reserve(cycle.size());
    for (std::size_t i = 0; i < cycle.size(); ++i) {
        sides.push_back(polygon_edge{cycle[i], cycle[(i + 1) % cycle.size()]});
    }
    return sides;
}

// M1: strictly increasing in point_before; first and last extreme; the others lower or upper.

// M2: no point repeats in a region, and two sides that are not neighbours never meet.

// The points the boundary has (the corners) and the bitwise key of a point.
using key = std::pair<double, double>;
key key_of(gltfx_vec2_world p) { return {p.x, p.y}; }

// M4: every boundary edge is one side of exactly one region, with the painted side to its left, and
// every other side is a diagonal that sits in exactly two regions, once in each direction. The
// vertices of the regions are the corners, bit for bit, and nothing else. Returns the number of
// diagonals (distinct unordered pairs), or -1 on a violation.

// M3: a sample off every side is painted exactly when the rule says so, and it lies in exactly one
// region then (and in none otherwise). Returns the samples checked, or -1 on a violation.

// Every region of a scene is M1 and M2, the sides match M4, and the samples match M3. Returns the
// number of diagonals, or -1 on a violation (the caller counts it as a failure).

// Full path on a scene: fill, corners, regions, then the oracle. Returns the diagonals, or -1.
// A check that names its step when it fails, so a failure says where it stopped.
void step_check(bool ok, std::string_view name, std::string_view step) {
    if (!ok) {
        std::println("polygon_monotone_test: FALHOU {} etapa={}", name, step);
    }
    count_check(ok, name);
}

// The diagonal set of a scene, as the unordered pairs of sides that lie in two regions.

// A hand case of Emenda 16: the scene, and the one diagonal it must add.

} // namespace

// A scene from a list of edges read as consecutive contours of `per` edges (0 for one contour).
static scene scene_of_edges(const std::vector<polygon_edge> &list, std::size_t per) {
    scene s;
    const std::size_t len = per == 0 ? list.size() : per;
    for (std::size_t i = 0; i < list.size(); i += len) {
        for (std::size_t j = i; j < i + len && j < list.size(); ++j) {
            s.points.push_back(list[j].from);
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

// ---- P6: the triangulation of each region (Emenda 18)
// --------------------------------------------

namespace {

using glintfx::draw2d::monotone_set;
using glintfx::draw2d::release_monotone_set;
using glintfx::draw2d::release_region_triangles;
using glintfx::draw2d::triangle_report;
using glintfx::draw2d::triangulate_monotone;
using tri = std::array<std::uint32_t, 3>;

struct tri_run {
    boundary_status status = boundary_status::fault;
    std::vector<tri> triangles;
    triangle_report report{};
};

// Triangulates a set and copies the triangles out. The buffer is released.
tri_run run_triangles(const monotone_set &set, const batch_allocator &alloc) {
    pod_buffer<std::uint32_t> out;
    triangle_report rep{};
    tri_run r;
    r.status = triangulate_monotone(alloc, set, out, rep);
    r.report = rep;
    for (std::size_t i = 0; i + 2 < out.size; i += 3) {
        r.triangles.push_back(tri{out.data[i], out.data[i + 1], out.data[i + 2]});
    }
    release_region_triangles(alloc, out);
    return r;
}

// The regions of a set as vectors, in order.
std::vector<std::vector<monotone_point>> regions_of(const monotone_set &set) {
    std::vector<std::vector<monotone_point>> out;
    std::size_t begin = 0;
    for (std::size_t i = 0; i < set.monotone_ends.size; ++i) {
        const std::size_t end = set.monotone_ends.data[i];
        out.emplace_back(set.monotone_points.data + begin, set.monotone_points.data + end);
        begin = end;
    }
    return out;
}

// Counterclockwise sign of the triangle a, b, p, by an exact product.
int orient(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world p) {
    return sgn(exact_cross(a, b, b, p).sign);
}

// Index of the region holding point index i, by the ranges of the set.
std::size_t region_of(const monotone_set &set, std::uint32_t i) {
    std::size_t begin = 0;
    for (std::size_t r = 0; r < set.monotone_ends.size; ++r) {
        const std::size_t end = set.monotone_ends.data[r];
        if (i >= begin && i < end) {
            return r;
        }
        begin = end;
    }
    return k_none;
}

// T1 to T4 on the indexes: orientation, count k - 2 per region, indexes inside the region, and the
// conformity of the sides. Prints the first failure and returns false.
bool check_structure(std::string_view name, const monotone_set &set, const tri_run &r) {
    const auto regions = regions_of(set);
    std::vector<std::size_t> per(regions.size(), 0);
    std::map<std::pair<key, key>, int> directed;
    for (const tri &t : r.triangles) {
        const std::size_t reg = region_of(set, t[0]);
        const bool same =
            reg != k_none && region_of(set, t[1]) == reg && region_of(set, t[2]) == reg;
        const bool distinct = t[0] != t[1] && t[1] != t[2] && t[0] != t[2];
        if (!same || !distinct) {
            std::println("polygon_monotone_test: FALHOU {} T3 indices", name);
            return false;
        }
        const auto at = [&set](std::uint32_t i) { return set.monotone_points.data[i].at; };
        if (orient(at(t[0]), at(t[1]), at(t[2])) <= 0) {
            std::println("polygon_monotone_test: FALHOU {} T1 orientacao", name);
            return false;
        }
        ++per[reg];
        for (int e = 0; e < 3; ++e) {
            const auto a = at(t[e]);
            const auto b = at(t[(e + 1) % 3]);
            ++directed[{key_of(a), key_of(b)}];
        }
    }
    std::set<std::pair<key, key>> sides;
    for (std::size_t r2 = 0; r2 < regions.size(); ++r2) {
        const std::size_t k = regions[r2].size();
        if (k < 3 || per[r2] != k - 2) {
            std::println("polygon_monotone_test: FALHOU {} T2 contagem regiao={} k={} tri={}", name,
                         r2, k, per[r2]);
            return false;
        }
        for (const polygon_edge &e : sides_of(cycle_of(regions[r2]))) {
            sides.insert({key_of(e.from), key_of(e.to)});
        }
    }
    for (const auto &[edge, count] : directed) {
        const std::pair<key, key> back{edge.second, edge.first};
        const auto reverse = directed.find(back);
        const int reverse_count = reverse == directed.end() ? 0 : reverse->second;
        if (count != 1 || (sides.count(edge) == 0 && reverse_count != 1)) {
            std::println("polygon_monotone_test: FALHOU {} T4 conformidade", name);
            return false;
        }
    }
    for (const auto &side : sides) {
        const auto found = directed.find(side);
        if (found == directed.end() || found->second != 1) {
            std::println("polygon_monotone_test: FALHOU {} T4 lado sem triangulo", name);
            return false;
        }
    }
    return true;
}

// T5: samples off every side, painted by the rule on the input edges, inside exactly one triangle
// when painted and none when not. Returns the samples checked, and the ones skipped, in `skipped`.
long check_cover_tri(std::string_view name, const monotone_set &set, const tri_run &r,
                     const std::vector<polygon_edge> &input, gltfx_fill_rule rule, long &skipped) {
    double min_x = 0;
    double max_x = 0;
    double min_y = 0;
    double max_y = 0;
    bool first = true;
    for (std::size_t i = 0; i < set.monotone_points.size; ++i) {
        const gltfx_vec2_world p = set.monotone_points.data[i].at;
        if (first || p.x < min_x)
            min_x = p.x;
        if (first || p.x > max_x)
            max_x = p.x;
        if (first || p.y < min_y)
            min_y = p.y;
        if (first || p.y > max_y)
            max_y = p.y;
        first = false;
    }
    std::uint32_t seed = 9001u;
    long checked = 0;
    skipped = 0;
    for (int n = 0; n < 240; ++n) {
        seed = seed * 1664525u + 1013904223u;
        const double x =
            std::floor(min_x - 1 + (seed >> 8) % static_cast<std::uint32_t>(max_x - min_x + 3)) +
            0.5;
        seed = seed * 1664525u + 1013904223u;
        const double y =
            std::floor(min_y - 1 + (seed >> 8) % static_cast<std::uint32_t>(max_y - min_y + 3)) +
            0.25;
        const gltfx_vec2_world s{x, y};
        bool near = false;
        for (const polygon_edge &e : input) {
            near = near || dist_to_segment(s, e) <= 1e-6;
        }
        for (const tri &t : r.triangles) {
            for (int e = 0; e < 3; ++e) {
                const polygon_edge side{set.monotone_points.data[t[e]].at,
                                        set.monotone_points.data[t[(e + 1) % 3]].at};
                near = near || dist_to_segment(s, side) <= 1e-6;
            }
        }
        if (near) {
            ++skipped;
            continue;
        }
        ++checked;
        const bool painted = filled_by_rule(sunday(input, s), rule);
        int inside = 0;
        for (const tri &t : r.triangles) {
            const auto a = set.monotone_points.data[t[0]].at;
            const auto b = set.monotone_points.data[t[1]].at;
            const auto c = set.monotone_points.data[t[2]].at;
            if (orient(a, b, s) > 0 && orient(b, c, s) > 0 && orient(c, a, s) > 0) {
                ++inside;
            }
        }
        if (inside != (painted ? 1 : 0)) {
            std::println("polygon_monotone_test: FALHOU {} T5 cobertura ({}, {})", name, x, y);
            return -1;
        }
    }
    return checked;
}

// T6: no two triangles share interior. Separating axis on the sides of each pair, exact.
long check_overlap_tri(std::string_view name, const monotone_set &set, const tri_run &r) {
    const auto at = [&set](std::uint32_t i) { return set.monotone_points.data[i].at; };
    const std::size_t n = r.triangles.size();
    long pairs = 0;
    const auto separated = [&](const tri &x, const tri &y) {
        for (int e = 0; e < 3; ++e) {
            const auto a = at(x[e]);
            const auto b = at(x[(e + 1) % 3]);
            bool all_outside = true;
            for (int v = 0; v < 3; ++v) {
                all_outside = all_outside && orient(a, b, at(y[v])) <= 0;
            }
            if (all_outside) {
                return true;
            }
        }
        return false;
    };
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            ++pairs;
            if (!separated(r.triangles[i], r.triangles[j]) &&
                !separated(r.triangles[j], r.triangles[i])) {
                std::println("polygon_monotone_test: FALHOU {} T6 sobreposicao {} {}", name, i, j);
                return -1;
            }
        }
    }
    return pairs;
}

// Edges of a scene, as the input of the rule.
std::vector<polygon_edge> edges_of(const scene &s) {
    std::vector<polygon_edge> list;
    std::size_t begin = 0;
    for (std::uint32_t end : s.ends) {
        for (std::size_t i = begin; i < end; ++i) {
            const std::size_t next = i + 1 == end ? begin : i + 1;
            list.push_back(polygon_edge{s.points[i], s.points[next]});
        }
        begin = end;
    }
    return list;
}

// Checksum of the triangles, printed so that two runs can be compared (the S4 sketch).
std::uint64_t checksum_of(const tri_run &r) {
    std::uint64_t sum = 0;
    for (const tri &t : r.triangles) {
        sum = sum * 1000003ULL + static_cast<std::uint64_t>(t[0]) * 7919ULL +
              static_cast<std::uint64_t>(t[1]) * 104729ULL + t[2];
    }
    return sum;
}

// The whole path on a scene: boundary, corners, partition, triangulation, and the oracle T1 to T6.
// Returns the triangles, or -1 when a check fails.
long monotone_triangles_case(std::string_view name, const scene &s, gltfx_fill_rule rule) {
    built b;
    step_check(build_scene(s, b), name, "build");
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, rule, filled_ok);
    step_check(filled_ok, name, "fill");
    const corner_run c = run_corners(filled, default_batch_allocator());
    step_check(c.status == boundary_status::ok, name, "corners");
    monotone_set set;
    monotone_report prep{};
    const monotone_input in{std::span<const filled_edge>{filled.data(), filled.size()},
                            std::span<const filled_corner>{c.corners.data(), c.corners.size()}};
    step_check(partition_monotone(default_batch_allocator(), in, set, prep) == boundary_status::ok,
               name, "partition");
    const tri_run r = run_triangles(set, default_batch_allocator());
    step_check(r.status == boundary_status::ok, name, "triangulate");
    const bool structure = check_structure(name, set, r);
    count_check(structure, name);
    long skipped = 0;
    const long checked = check_cover_tri(name, set, r, edges_of(s), rule, skipped);
    count_check(checked > 0 && skipped * 10 <= checked + skipped, name);
    long pairs = 0;
    if (r.triangles.size() <= 512) {
        pairs = check_overlap_tri(name, set, r);
        count_check(pairs >= 0, name);
    }
    std::println(
        "polygon_monotone_test: {} triangulos={} regioes={} amostras={} puladas={} pares={} chk={}",
        name, r.triangles.size(), set.monotone_ends.size, checked, skipped, pairs, checksum_of(r));
    release_monotone_set(default_batch_allocator(), set);
    return static_cast<long>(r.triangles.size());
}

} // namespace

// Case 1, the minimal one: one triangle, with the three indexes of its region.
GLINTFX_TEST(triangles_three_points) {
    scene s;
    add_contour(s, {{0, 0}, {4, 1}, {1, 3}});
    count_check(monotone_triangles_case("triangles_three_points", s, gltfx_fill_rule::nonzero) == 1,
                "triangles_three_points_count");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Case 2: a convex polygon of 32 vertices (the parabola and its chord) gives 30 triangles.
GLINTFX_TEST(triangles_convex) {
    scene s;
    std::vector<gltfx_vec2_world> pts;
    pts.reserve(32);
    for (int x = 0; x < 32; ++x) {
        pts.push_back({static_cast<double>(x), static_cast<double>(x * x)});
    }
    for (gltfx_vec2_world p : pts) {
        s.points.push_back(p);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    count_check(monotone_triangles_case("triangles_convex", s, gltfx_fill_rule::nonzero) == 30,
                "triangles_convex_count");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Case 3: the long reflex chain: the lower chain is the hump -(x - 16)^2, the upper one a straight
// edge.
GLINTFX_TEST(triangles_reflex_fan) {
    scene s;
    std::vector<gltfx_vec2_world> pts;
    pts.reserve(33);
    for (int x = 0; x <= 32; ++x) {
        pts.push_back({static_cast<double>(x), -static_cast<double>((x - 16) * (x - 16))});
    }
    pts.push_back({32, 32});
    pts.push_back({0, 32});
    for (gltfx_vec2_world p : pts) {
        s.points.push_back(p);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    const long n = monotone_triangles_case("triangles_reflex_fan", s, gltfx_fill_rule::nonzero);
    count_check(n > 0, "triangles_reflex_fan_nonempty");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Case 4: the comb of 16 teeth (alternating chains and re-pushes).
GLINTFX_TEST(triangles_comb) {
    const scene s = scene_of_edges(comb_teeth(16), 0);
    count_check(monotone_triangles_case("triangles_comb", s, gltfx_fill_rule::nonzero) > 0,
                "triangles_comb_nonempty");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Case 5: the nested squares of the P4 families, small.
GLINTFX_TEST(triangles_spiral) {
    const scene s = scene_of_edges(rings(4), 4);
    count_check(monotone_triangles_case("triangles_spiral", s, gltfx_fill_rule::nonzero) > 0,
                "triangles_spiral_nonempty");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Case 6: collinear points on the sides, kept (a), and five collinear points on a lower chain (b).
GLINTFX_TEST(triangles_collinear) {
    scene a;
    add_contour(a, {{0, 0},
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
    count_check(
        monotone_triangles_case("triangles_collinear_square", a, gltfx_fill_rule::nonzero) == 14,
        "triangles_collinear_square_count");
    scene b;
    add_contour(b, {{0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {5, 3}, {0, 3}});
    count_check(monotone_triangles_case("triangles_collinear_chain", b, gltfx_fill_rule::nonzero) >
                    0,
                "triangles_collinear_chain_nonempty");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Case 7: the degenerate shapes: an empty chain (a triangle), the vertical steps, the pinch, the
// bowtie.
GLINTFX_TEST(triangles_degenerate) {
    scene steps;
    std::vector<gltfx_vec2_world> pts = {{0, 0}, {8, 0}, {8, 8}};
    for (int x = 7; x >= 1; --x) {
        pts.push_back({static_cast<double>(x), static_cast<double>(x + 1)});
        pts.push_back({static_cast<double>(x), static_cast<double>(x)});
    }
    pts.push_back({0, 1});
    for (gltfx_vec2_world p : pts) {
        steps.points.push_back(p);
    }
    steps.ends.push_back(static_cast<std::uint32_t>(steps.points.size()));
    monotone_triangles_case("triangles_degenerate_steps", steps, gltfx_fill_rule::nonzero);
    scene pinch = square_scene(0, 0, 4, 4);
    add_contour(pinch, {{1, 1}, {2, 1}, {2, 2}, {1, 2}});
    add_contour(pinch, {{2, 2}, {3, 2}, {3, 3}, {2, 3}});
    monotone_triangles_case("triangles_degenerate_pinch_nonzero", pinch, gltfx_fill_rule::nonzero);
    monotone_triangles_case("triangles_degenerate_pinch_even_odd", pinch,
                            gltfx_fill_rule::even_odd);
    scene bow;
    add_contour(bow, {{0, 0}, {2, 2}, {2, 0}, {0, 2}});
    monotone_triangles_case("triangles_degenerate_bowtie_nonzero", bow, gltfx_fill_rule::nonzero);
    monotone_triangles_case("triangles_degenerate_bowtie_even_odd", bow, gltfx_fill_rule::even_odd);
    scene tri_chain;
    add_contour(tri_chain, {{0, 0}, {4, 0}, {0, 4}});
    count_check(monotone_triangles_case("triangles_degenerate_one_chain", tri_chain,
                                        gltfx_fill_rule::nonzero) == 1,
                "triangles_degenerate_one_chain_count");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Case 8: the random family of Emenda 10, same seeds, both rules.
GLINTFX_TEST(triangles_random_oracle) {
    std::size_t scenes = 0;
    for (std::uint32_t seed = 1; seed <= 16; ++seed) {
        std::uint32_t state = seed * 7919u + 12345u;
        const scene s = random_scene(state);
        for (gltfx_fill_rule rule : {gltfx_fill_rule::nonzero, gltfx_fill_rule::even_odd}) {
            monotone_triangles_case("triangles_random_oracle", s, rule);
            ++scenes;
        }
    }
    std::println("polygon_monotone_test: aleatorios cenas={} casos={}", scenes, g_checks);
}

// Case 9: out of memory armed at each allocation point; the call answers out_of_memory, gives no
// triangle, and every block comes back.
namespace {
std::size_t tri_live = 0;
std::size_t tri_calls = 0;
std::size_t tri_fail_at = k_none;

void *tri_reallocate(void *block, std::size_t bytes) noexcept {
    ++tri_calls;
    if (tri_calls == tri_fail_at) {
        return nullptr;
    }
    if (block == nullptr) {
        ++tri_live;
    }
    return std::realloc(block, bytes);
}

void tri_release(void *block) noexcept {
    if (block != nullptr) {
        --tri_live;
        std::free(block);
    }
}
} // namespace

GLINTFX_TEST(triangles_out_of_memory) {
    scene s = square_scene(0, 0, 4, 4);
    add_contour(s, {{1, 1}, {1, 3}, {3, 3}, {3, 1}});
    built b;
    count_check(build_scene(s, b), "triangles_oom_build");
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, gltfx_fill_rule::nonzero, filled_ok);
    const corner_run c = run_corners(filled, default_batch_allocator());
    monotone_set set;
    monotone_report prep{};
    const monotone_input in{std::span<const filled_edge>{filled.data(), filled.size()},
                            std::span<const filled_corner>{c.corners.data(), c.corners.size()}};
    count_check(partition_monotone(default_batch_allocator(), in, set, prep) == boundary_status::ok,
                "triangles_oom_partition");
    const batch_allocator counted{tri_reallocate, tri_release};
    tri_fail_at = k_none;
    tri_calls = 0;
    tri_live = 0;
    const tri_run whole = run_triangles(set, counted);
    count_check(whole.status == boundary_status::ok, "triangles_oom_whole");
    count_check(tri_live == 0, "triangles_oom_whole_balance");
    const std::size_t points = tri_calls;
    std::size_t armed = 0;
    for (std::size_t at = 1; at <= points; ++at) {
        tri_fail_at = at;
        tri_calls = 0;
        tri_live = 0;
        const tri_run r = run_triangles(set, counted);
        count_check(r.status == boundary_status::out_of_memory, "triangles_oom_status");
        count_check(r.triangles.empty(), "triangles_oom_empty");
        count_check(tri_live == 0, "triangles_oom_balance");
        ++armed;
    }
    tri_fail_at = k_none;
    std::println("polygon_monotone_test: pontos_armados={} casos={}", armed, g_checks);
    count_check(armed > 0, "triangles_oom_points_armed");
    release_monotone_set(default_batch_allocator(), set);
}

// Case 10: the cost, against 16 * V (V = the points of the regions) and the floors of the scene.
namespace {
void check_triangle_cost(std::string_view name, const scene &s) {
    built b;
    step_check(build_scene(s, b), name, "build");
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, gltfx_fill_rule::nonzero, filled_ok);
    const corner_run c = run_corners(filled, default_batch_allocator());
    monotone_set set;
    monotone_report prep{};
    const monotone_input in{std::span<const filled_edge>{filled.data(), filled.size()},
                            std::span<const filled_corner>{c.corners.data(), c.corners.size()}};
    step_check(partition_monotone(default_batch_allocator(), in, set, prep) == boundary_status::ok,
               name, "partition");
    const tri_run r = run_triangles(set, default_batch_allocator());
    step_check(r.status == boundary_status::ok, name, "triangulate");
    const std::uint64_t v = set.monotone_points.size;
    std::uint64_t push_floor = 0;
    std::uint64_t pop_floor = 0;
    std::uint64_t predicate_floor = 0;
    std::size_t begin = 0;
    for (std::size_t reg = 0; reg < set.monotone_ends.size; ++reg) {
        const std::size_t end = set.monotone_ends.data[reg];
        const std::size_t k = end - begin;
        push_floor += k - 1;
        pop_floor += k >= 3 ? k - 3 : 0;
        for (std::size_t j = begin + 2; j + 1 < end; ++j) {
            predicate_floor +=
                set.monotone_points.data[j].chain == set.monotone_points.data[j - 1].chain ? 1 : 0;
        }
        begin = end;
    }
    const std::uint64_t limit = 16 * v;
    std::println(
        "polygon_monotone_test: custo {} V={} custo={} limite={} push={}/{} pop={}/{} pred={}/{}",
        name, v, r.report.cost, limit, r.report.stack_pushes, push_floor, r.report.stack_pops,
        pop_floor, r.report.predicate_calls, predicate_floor);
    count_check(r.report.cost > 0 && r.report.cost <= limit, name);
    count_check(r.report.stack_pushes >= push_floor, name);
    count_check(r.report.stack_pops >= pop_floor, name);
    count_check(r.report.predicate_calls >= predicate_floor, name);
    count_check(r.report.cost ==
                    r.report.predicate_calls + r.report.stack_pushes + r.report.stack_pops,
                name);
    release_monotone_set(default_batch_allocator(), set);
}
} // namespace

GLINTFX_TEST(triangles_cost_convex) {
    check_triangle_cost("triangles_cost_convexo", scene_of_edges(convex_chain(65536), 0));
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(triangles_cost_comb) {
    check_triangle_cost("triangles_cost_pente", scene_of_edges(comb_teeth(16384), 0));
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(triangles_cost_bands) {
    check_triangle_cost("triangles_cost_faixas", scene_of_edges(bands(8192), 4));
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// The reflex fan with 2^16 points: the family where the three floors must be positive.
GLINTFX_TEST(triangles_cost_reflex_fan) {
    scene s;
    std::vector<gltfx_vec2_world> pts;
    pts.reserve(65537);
    const int n = 65536;
    for (int x = 0; x <= n; ++x) {
        const double dx = static_cast<double>(x) - static_cast<double>(n) / 2.0;
        pts.push_back({static_cast<double>(x), -dx * dx});
    }
    pts.push_back({static_cast<double>(n), 1.0e9});
    pts.push_back({0.0, 1.0e9});
    for (gltfx_vec2_world p : pts) {
        s.points.push_back(p);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    check_triangle_cost("triangles_cost_leque_reflexo", s);
    std::println("polygon_monotone_test: casos={}", g_checks);
}
