// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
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

// polygon_monotone_test - R2D-FILL-POLYGON, P5c-2 (Emenda 10 section 4 and Emenda 16): the regions.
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
static std::uint64_t ceil_log2_of(std::uint64_t s) {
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

regions_run run_monotone(const std::vector<filled_edge> &edges,
                         const std::vector<filled_corner> &corners, const batch_allocator &alloc) {
    monotone_set set;
    monotone_report rep{};
    const monotone_input input{std::span<const filled_edge>{edges.data(), edges.size()},
                               std::span<const filled_corner>{corners.data(), corners.size()}};
    regions_run r;
    r.status = partition_monotone(alloc, input, set, rep);
    r.report = rep;
    if (r.status == boundary_status::ok) {
        std::size_t begin = 0;
        for (std::size_t i = 0; i < set.monotone_ends.size; ++i) {
            const std::size_t end = set.monotone_ends.data[i];
            r.regions.emplace_back(set.monotone_points.data + begin,
                                   set.monotone_points.data + end);
            begin = end;
        }
    }
    release_monotone_set(alloc, set);
    return r;
}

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
bool monotone_ok(const std::vector<monotone_point> &region) {
    if (region.size() < 3) {
        return false;
    }
    if (region.front().chain != monotone_chain::extreme ||
        region.back().chain != monotone_chain::extreme) {
        return false;
    }
    for (std::size_t i = 1; i + 1 < region.size(); ++i) {
        if (region[i].chain == monotone_chain::extreme) {
            return false;
        }
    }
    for (std::size_t i = 1; i < region.size(); ++i) {
        if (!point_before(region[i - 1].at, region[i].at)) {
            return false;
        }
    }
    return true;
}

bool segments_meet(const polygon_edge &a, const polygon_edge &b) {
    const int o1 = sgn(exact_cross(a.from, a.to, a.from, b.from).sign);
    const int o2 = sgn(exact_cross(a.from, a.to, a.from, b.to).sign);
    const int o3 = sgn(exact_cross(b.from, b.to, b.from, a.from).sign);
    const int o4 = sgn(exact_cross(b.from, b.to, b.from, a.to).sign);
    if (o1 == 0 && o2 == 0 && o3 == 0 && o4 == 0) {
        // collinear: they meet when their ranges in point_before overlap, touching included
        const gltfx_vec2_world a_lo = point_before(a.from, a.to) ? a.from : a.to;
        const gltfx_vec2_world a_hi = point_before(a.from, a.to) ? a.to : a.from;
        const gltfx_vec2_world b_lo = point_before(b.from, b.to) ? b.from : b.to;
        const gltfx_vec2_world b_hi = point_before(b.from, b.to) ? b.to : b.from;
        return !(point_before(a_hi, b_lo) || point_before(b_hi, a_lo));
    }
    return o1 * o2 <= 0 && o3 * o4 <= 0;
}

// M2: no point repeats in a region, and two sides that are not neighbours never meet.
bool simple_ok(const std::vector<gltfx_vec2_world> &cycle) {
    const std::vector<polygon_edge> sides = sides_of(cycle);
    for (std::size_t i = 0; i < cycle.size(); ++i) {
        for (std::size_t j = i + 1; j < cycle.size(); ++j) {
            if (same_point(cycle[i], cycle[j])) {
                return false;
            }
        }
    }
    for (std::size_t i = 0; i < sides.size(); ++i) {
        for (std::size_t j = i + 2; j < sides.size(); ++j) {
            if (i == 0 && j + 1 == sides.size()) {
                continue;
            }
            if (segments_meet(sides[i], sides[j])) {
                return false;
            }
        }
    }
    return true;
}

// The points the boundary has (the corners) and the bitwise key of a point.
using key = std::pair<double, double>;
key key_of(gltfx_vec2_world p) { return {p.x, p.y}; }

// M4: every boundary edge is one side of exactly one region, with the painted side to its left, and
// every other side is a diagonal that sits in exactly two regions, once in each direction. The
// vertices of the regions are the corners, bit for bit, and nothing else. Returns the number of
// diagonals (distinct unordered pairs), or -1 on a violation.
long check_conformity(const std::vector<filled_edge> &edges,
                      const std::vector<filled_corner> &corners,
                      const std::vector<std::vector<monotone_point>> &regions) {
    std::map<std::pair<key, key>, int> directed;
    std::set<key> seen_points;
    for (const auto &region : regions) {
        const std::vector<gltfx_vec2_world> cycle = cycle_of(region);
        for (const polygon_edge &s : sides_of(cycle)) {
            ++directed[{key_of(s.from), key_of(s.to)}];
        }
        for (const monotone_point &p : region) {
            seen_points.insert(key_of(p.at));
        }
    }
    std::set<key> corner_points;
    for (const filled_corner &c : corners) {
        corner_points.insert(key_of(c.at));
    }
    if (seen_points != corner_points) {
        return -1;
    }
    std::set<std::pair<key, key>> boundary;
    for (const filled_edge &e : edges) {
        const gltfx_vec2_world from = e.filled_on_left ? e.left : e.right;
        const gltfx_vec2_world to = e.filled_on_left ? e.right : e.left;
        boundary.insert({key_of(from), key_of(to)});
        if (directed[{key_of(from), key_of(to)}] != 1) {
            return -1;
        }
    }
    long diagonals = 0;
    for (const auto &[pair, count] : directed) {
        if (boundary.count(pair) != 0) {
            continue;
        }
        const std::pair<key, key> back{pair.second, pair.first};
        if (count != 1 || directed[back] != 1) {
            return -1;
        }
        if (pair.first < pair.second) {
            ++diagonals;
        }
    }
    return diagonals;
}

// M3: a sample off every side is painted exactly when the rule says so, and it lies in exactly one
// region then (and in none otherwise). Returns the samples checked, or -1 on a violation.
long check_coverage(const std::vector<polygon_edge> &input, gltfx_fill_rule rule,
                    const std::vector<std::vector<monotone_point>> &regions,
                    const std::vector<polygon_edge> &all_sides, std::uint32_t &seed) {
    std::vector<std::vector<polygon_edge>> region_sides;
    region_sides.reserve(regions.size());
    for (const auto &region : regions) {
        region_sides.push_back(sides_of(cycle_of(region)));
    }
    long checked = 0;
    for (int n = 0; n < 240; ++n) {
        seed = seed * 1664525u + 1013904223u;
        const double x = static_cast<double>(static_cast<int>(seed >> 16) % 129 - 64) + 0.5;
        seed = seed * 1664525u + 1013904223u;
        const double y = static_cast<double>(static_cast<int>(seed >> 16) % 129 - 64) + 0.25;
        const gltfx_vec2_world s{x, y};
        bool near = false;
        for (const polygon_edge &e : all_sides) {
            near = near || dist_to_segment(s, e) <= 1e-6;
        }
        if (near) {
            continue;
        }
        ++checked;
        const bool painted = filled_by_rule(sunday(input, s), rule);
        int inside = 0;
        for (const auto &sides : region_sides) {
            if (sunday(sides, s) == 1) {
                ++inside;
            }
        }
        if (inside != (painted ? 1 : 0)) {
            return -1;
        }
    }
    return checked;
}

// Every region of a scene is M1 and M2, the sides match M4, and the samples match M3. Returns the
// number of diagonals, or -1 on a violation (the caller counts it as a failure).
long verify_regions(const std::vector<polygon_edge> &input, const std::vector<filled_edge> &edges,
                    const std::vector<filled_corner> &corners, gltfx_fill_rule rule,
                    const regions_run &r, std::string_view name) {
    for (const auto &region : r.regions) {
        if (!monotone_ok(region) || !simple_ok(cycle_of(region))) {
            std::println("polygon_monotone_test: FALHOU {} M1/M2", name);
            return -1;
        }
    }
    const long diagonals = check_conformity(edges, corners, r.regions);
    if (diagonals < 0) {
        std::println("polygon_monotone_test: FALHOU {} M4", name);
        return -1;
    }
    std::vector<polygon_edge> all;
    for (const auto &region : r.regions) {
        for (const polygon_edge &s : sides_of(cycle_of(region))) {
            all.push_back(s);
        }
    }
    std::uint32_t seed = 4242u;
    const long checked = check_coverage(input, rule, r.regions, all, seed);
    if (checked <= 0) {
        std::println("polygon_monotone_test: FALHOU {} M3 (conferidas={})", name, checked);
        return -1;
    }
    return diagonals;
}

// Full path on a scene: fill, corners, regions, then the oracle. Returns the diagonals, or -1.
// A check that names its step when it fails, so a failure says where it stopped.
void step_check(bool ok, std::string_view name, std::string_view step) {
    if (!ok) {
        std::println("polygon_monotone_test: FALHOU {} etapa={}", name, step);
    }
    count_check(ok, name);
}

long monotone_scene(std::string_view name, const scene &s, gltfx_fill_rule rule,
                    std::optional<std::size_t> expected_regions) {
    built b;
    step_check(build_scene(s, b), name, "build");
    bool filled_ok = false;
    const std::vector<filled_edge> edges = boundary_of(b, rule, filled_ok);
    step_check(filled_ok, name, "fill");
    const corner_run c = run_corners(edges, default_batch_allocator());
    step_check(c.status == boundary_status::ok, name, "corners");
    const regions_run r = run_monotone(edges, c.corners, default_batch_allocator());
    step_check(r.status == boundary_status::ok, name, "regions");
    const long diagonals = verify_regions(b.edges, edges, c.corners, rule, r, name);
    step_check(diagonals >= 0, name, "verify");
    if (expected_regions) {
        count_check(r.regions.size() == *expected_regions, name);
    }
    std::println("polygon_monotone_test: {} regioes={} diagonais={} arestas={}", name,
                 r.regions.size(), diagonals, edges.size());
    return diagonals;
}

// The diagonal set of a scene, as the unordered pairs of sides that lie in two regions.
std::set<std::pair<key, key>> diagonal_set(const std::vector<filled_edge> &edges,
                                           const regions_run &r) {
    std::map<std::pair<key, key>, int> count;
    for (const auto &region : r.regions) {
        for (const polygon_edge &s : sides_of(cycle_of(region))) {
            ++count[{key_of(s.from), key_of(s.to)}];
        }
    }
    std::set<std::pair<key, key>> diagonals;
    for (const auto &[pair, n] : count) {
        bool boundary = false;
        for (const filled_edge &e : edges) {
            const gltfx_vec2_world from = e.filled_on_left ? e.left : e.right;
            const gltfx_vec2_world to = e.filled_on_left ? e.right : e.left;
            boundary = boundary || (key_of(from) == pair.first && key_of(to) == pair.second);
        }
        if (!boundary && pair.first < pair.second) {
            diagonals.insert({pair.first, pair.second});
        }
    }
    return diagonals;
}

// A hand case of Emenda 16: the scene, and the one diagonal it must add.
void check_hand_case(std::string_view name, const scene &s, gltfx_vec2_world a,
                     gltfx_vec2_world b) {
    built bt;
    count_check(build_scene(s, bt), name);
    bool filled_ok = false;
    const std::vector<filled_edge> edges = boundary_of(bt, gltfx_fill_rule::nonzero, filled_ok);
    count_check(filled_ok, name);
    const corner_run c = run_corners(edges, default_batch_allocator());
    count_check(c.status == boundary_status::ok, name);
    const regions_run r = run_monotone(edges, c.corners, default_batch_allocator());
    count_check(r.status == boundary_status::ok, name);
    count_check(verify_regions(bt.edges, edges, c.corners, gltfx_fill_rule::nonzero, r, name) == 1,
                name);
    const std::set<std::pair<key, key>> got = diagonal_set(edges, r);
    const key ka = key_of(a);
    const key kb = key_of(b);
    const std::pair<key, key> want =
        ka < kb ? std::pair<key, key>{ka, kb} : std::pair<key, key>{kb, ka};
    count_check(got.size() == 1 && got.count(want) == 1, name);
    std::println("polygon_monotone_test: {} diagonal_esperada_obtida={}", name, got.size());
}

} // namespace

// Emenda 16, case S: the divisions and the regular vertex below, with no diagonal of its own.
GLINTFX_TEST(monotone_case_S) {
    scene s;
    add_contour(s, {{0, -2}, {4, -2}, {2, 0}, {4, 2}, {0, 2}});
    check_hand_case("monotone_case_S", s, {2, 0}, {0, 2});
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Emenda 16, case M: a merge, and the regular vertex above that uses the merge's helper.
GLINTFX_TEST(monotone_case_M) {
    scene s;
    add_contour(s, {{0, -2}, {4, -2}, {4, 2}, {0, 2}, {2, 0}});
    check_hand_case("monotone_case_M", s, {4, -2}, {2, 0});
    std::println("polygon_monotone_test: casos={}", g_checks);
}

// Emenda 16, case M': the regular vertex below with a diagonal (the branch of question 1).
GLINTFX_TEST(monotone_case_Mprime) {
    scene s;
    add_contour(s, {{0, -2}, {4, -2}, {4, 2}, {3, 3}, {0, 2}, {2, 0}});
    check_hand_case("monotone_case_Mprime", s, {3, 3}, {2, 0});
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_square) {
    monotone_scene("monotone_square", square_scene(0, 0, 2, 2), gltfx_fill_rule::nonzero, 1);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_triangle) {
    scene s;
    add_contour(s, {{0, 0}, {4, 1}, {1, 3}});
    monotone_scene("monotone_triangle", s, gltfx_fill_rule::nonzero, 1);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_arrow_concave) {
    scene s;
    add_contour(s, {{0, 0}, {4, 0}, {4, 3}, {6, 3}, {2, 6}, {-2, 3}, {0, 3}});
    const long d =
        monotone_scene("monotone_arrow_concave", s, gltfx_fill_rule::nonzero, std::nullopt);
    count_check(d >= 1, "monotone_arrow_concave_split");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_hole) {
    scene s = square_scene(0, 0, 4, 4);
    add_contour(s, {{1, 1}, {1, 3}, {3, 3}, {3, 1}});
    const long d = monotone_scene("monotone_hole", s, gltfx_fill_rule::nonzero, std::nullopt);
    count_check(d >= 1, "monotone_hole_diagonal");
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_vertical_steps) {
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
    monotone_scene("monotone_vertical_steps", s, gltfx_fill_rule::nonzero, 1);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_collinear_kept) {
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
    monotone_scene("monotone_collinear_kept", s, gltfx_fill_rule::nonzero, 1);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_pinch) {
    scene s = square_scene(0, 0, 4, 4);
    add_contour(s, {{1, 1}, {2, 1}, {2, 2}, {1, 2}});
    add_contour(s, {{2, 2}, {3, 2}, {3, 3}, {2, 3}});
    monotone_scene("monotone_pinch_nonzero", s, gltfx_fill_rule::nonzero, std::nullopt);
    monotone_scene("monotone_pinch_even_odd", s, gltfx_fill_rule::even_odd, std::nullopt);
    scene bow;
    add_contour(bow, {{0, 0}, {2, 2}, {2, 0}, {0, 2}});
    monotone_scene("monotone_bowtie", bow, gltfx_fill_rule::nonzero, std::nullopt);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_star_both_rules) {
    scene s;
    add_contour(s, {{0, 8}, {5, -6}, {-8, 3}, {8, 3}, {-5, -6}});
    monotone_scene("monotone_star_nonzero", s, gltfx_fill_rule::nonzero, std::nullopt);
    monotone_scene("monotone_star_even_odd", s, gltfx_fill_rule::even_odd, std::nullopt);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_random_oracle) {
    std::size_t scenes = 0;
    for (std::uint32_t seed = 1; seed <= 16; ++seed) {
        std::uint32_t state = seed * 7919u + 12345u;
        const scene s = random_scene(state);
        for (gltfx_fill_rule rule : {gltfx_fill_rule::nonzero, gltfx_fill_rule::even_odd}) {
            monotone_scene("monotone_random_oracle", s, rule, std::nullopt);
            ++scenes;
        }
    }
    std::println("polygon_monotone_test: aleatorios cenas={} casos={}", scenes, g_checks);
}

namespace {
// Floors of the scene (Emenda 12 style): the erases of the sweep, the descents with a tree that is
// not empty, and twice the diagonals of the output. Each is derived from the corners alone, and the
// sweep is replayed in the same order the algorithm uses.
struct sweep_floors {
    std::uint64_t erases = 0;
    std::uint64_t descents = 0;
};

sweep_floors floors_of(const std::vector<filled_edge> &edges,
                       const std::vector<filled_corner> &corners) {
    sweep_floors f;
    for (const filled_corner &c : corners) {
        const filled_edge &in = edges[c.edge_in];
        const filled_edge &out = edges[c.edge_out];
        const gltfx_vec2_world p = same_point(in.left, c.at) ? in.right : in.left;
        const gltfx_vec2_world n = same_point(out.left, c.at) ? out.right : out.left;
        const bool pa = point_before(p, c.at);
        const bool na = point_before(n, c.at);
        const bool in_tree = in.filled_on_left;
        if (!pa && !na) {
            if (exact_cross(p, c.at, c.at, n).sign < 0) {
                ++f.descents;
            }
        } else if (pa && na) {
            if (in_tree) {
                ++f.erases;
            }
            if (exact_cross(p, c.at, c.at, n).sign < 0) {
                ++f.descents;
            }
        } else if (pa) {
            if (in_tree) {
                ++f.erases;
            }
        } else {
            ++f.descents;
        }
    }
    return f;
}
} // namespace

// The cost of the regions stays within 32 m ceil(log2(m + 2)) on the four families, and every floor
// of its scene is met: the visits cover the erases, the predicates cover the descents on a tree
// that is not empty, and the sort covers twice the diagonals. Only the bands must move every
// parcel.
namespace {
void check_monotone_cost(std::string_view name, const std::vector<polygon_edge> &list,
                         bool must_move, std::optional<std::size_t> components) {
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
    built b;
    b.pieces.assign(pieces.data, pieces.data + pieces.size);
    alloc.release(edges.data);
    alloc.release(pieces.data);
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, gltfx_fill_rule::nonzero, filled_ok);
    count_check(filled_ok, name);
    const corner_run c = run_corners(filled, default_batch_allocator());
    count_check(c.status == boundary_status::ok, name);
    const regions_run r = run_monotone(filled, c.corners, default_batch_allocator());
    count_check(r.status == boundary_status::ok, name);
    const long diagonals = check_conformity(filled, c.corners, r.regions);
    count_check(diagonals >= 0, name);
    for (const auto &region : r.regions) {
        count_check(monotone_ok(region), name);
    }
    // Euler for simple polygons: each diagonal adds one region to each component.
    if (components) {
        count_check(static_cast<long>(r.regions.size()) ==
                        diagonals + static_cast<long>(*components),
                    name);
    }
    const sweep_floors f = floors_of(filled, c.corners);
    const std::uint64_t m = filled.size();
    const std::uint64_t limit = 32 * m * ceil_log2_of(m + 2);
    std::println("polygon_monotone_test: custo {} m={} custo={} limite={} visitas={}/{} "
                 "predicados_piso={} ordenacao={}/{} diagonais={}",
                 name, m, r.report.cost, limit, r.report.tree_visits, f.erases, f.descents,
                 r.report.sort_steps, 2 * static_cast<std::uint64_t>(diagonals), diagonals);
    count_check(r.report.cost > 0 && r.report.cost <= limit, name);
    count_check(r.report.tree_visits >= f.erases, name);
    count_check(r.report.sort_steps >= 2 * static_cast<std::uint64_t>(diagonals), name);
    count_check(r.report.cost == r.report.tree_visits + r.report.predicate_calls +
                                     r.report.find_below_charge + r.report.sort_steps,
                name);
    if (must_move) {
        count_check(f.erases > 0 && r.report.tree_visits > 0, name);
    }
}
} // namespace

GLINTFX_TEST(monotone_cost_convex) {
    check_monotone_cost("monotone_cost_convexo", convex_chain(65536), false, 1);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_cost_comb) {
    check_monotone_cost("monotone_cost_pente", comb_teeth(16384), false, 1);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_cost_rings) {
    check_monotone_cost("monotone_cost_espiral", rings(4096), false, std::nullopt);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

GLINTFX_TEST(monotone_cost_bands) {
    check_monotone_cost("monotone_cost_faixas", bands(8192), true, 8192);
    std::println("polygon_monotone_test: casos={}", g_checks);
}

namespace {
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

// Each allocation point is refused in turn: the call answers out_of_memory, gives no region, and
// gives back every block it took.
GLINTFX_TEST(monotone_out_of_memory) {
    scene s = square_scene(0, 0, 4, 4);
    add_contour(s, {{1, 1}, {1, 3}, {3, 3}, {3, 1}});
    built b;
    count_check(build_scene(s, b), "monotone_oom_build");
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, gltfx_fill_rule::nonzero, filled_ok);
    count_check(filled_ok, "monotone_oom_filled");
    const corner_run c = run_corners(filled, default_batch_allocator());
    const batch_allocator counted{counted_reallocate, counted_release};
    g_fail_at = k_none;
    g_calls = 0;
    g_live = 0;
    const regions_run whole = run_monotone(filled, c.corners, counted);
    count_check(whole.status == boundary_status::ok, "monotone_oom_whole");
    count_check(g_live == 0, "monotone_oom_whole_balance");
    const std::size_t points = g_calls;
    std::size_t armed = 0;
    for (std::size_t at = 1; at <= points; ++at) {
        g_fail_at = at;
        g_calls = 0;
        g_live = 0;
        const regions_run r = run_monotone(filled, c.corners, counted);
        count_check(r.status == boundary_status::out_of_memory, "monotone_oom_status");
        count_check(r.regions.empty(), "monotone_oom_empty");
        count_check(g_live == 0, "monotone_oom_balance");
        ++armed;
    }
    g_fail_at = k_none;
    std::println("polygon_monotone_test: pontos_armados={} casos={}", armed, g_checks);
    count_check(armed > 0, "monotone_oom_points_armed");
}
