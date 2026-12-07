// SPDX-License-Identifier: AGPL-3.0-or-later
// polygon_triangulation_scale_test - R2D-FILL-POLYGON, P7 (Emenda 20): the second executable. The
// scale family (convex, comb, bands, grid) with the stage floors and the cost ceilings. It runs
// apart from polygon_triangulation_test, so the two do not share a lock.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <numeric>
#include <print>
#include <span>
#include <string>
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
#include "draw2d/polygon_triangulation.hpp"
#include "draw2d/polygon_winding.hpp"
#include "harness/test_registry.hpp"
#include "polygon_triangulation_oracle.hpp"

// The sanitizer subset (Emenda 32): under AddressSanitizer every scene runs at 1/16 of its size,
// with the same claims. The subset is the build's own macro (MSVC defines it too).
#if defined(__SANITIZE_ADDRESS__)
constexpr bool k_built_under_asan = true;
#else
constexpr bool k_built_under_asan = false;
#endif
// The subset in use. The claims never read it: they read the build's fact (Emenda 33).
constexpr bool k_sanitizer_subset = k_built_under_asan;

namespace {

// The exact value of a claim for the build that runs (the build's fact, not the subset in use).
template <class T> constexpr T by_mode(T full, T asan) { return k_built_under_asan ? asan : full; }

using glintfx::gltfx_fill_rule;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::boundary_input;
using glintfx::draw2d::boundary_report;
using glintfx::draw2d::corner_report;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::exact_cross;
using glintfx::draw2d::fill_boundary;
using glintfx::draw2d::filled_corner;
using glintfx::draw2d::filled_edge;
using glintfx::draw2d::find_filled_corners;
using glintfx::draw2d::monotone_input;
using glintfx::draw2d::monotone_report;
using glintfx::draw2d::monotone_set;
using glintfx::draw2d::partition_monotone;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::point_before;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::release_filled_corners;
using glintfx::draw2d::release_filled_edges;
using glintfx::draw2d::release_monotone_set;
using glintfx::draw2d::same_point;
using glintfx::draw2d::split_polygon_edges;
using glintfx::draw2d::triangulation_report;
using glintfx::draw2d::triangulation_status;
using glintfx::test_p7::check;
using glintfx::test_p7::checks;
using glintfx::test_p7::run;
using glintfx::test_p7::run_out;
using glintfx::test_p7::scene;

} // namespace

namespace {

// The floors of the boundary (Emenda 12, a), derived from the sweep's pieces.
struct fill_floor {
    std::uint64_t tree = 0;
    std::uint64_t charge = 0;
    std::uint64_t queue = 0;
    std::uint64_t sorts = 0;
    std::uint64_t predicates = 0;
};

std::uint64_t ceil_log2_of(std::uint64_t v) {
    std::uint64_t bits = 0;
    while ((std::uint64_t{1} << bits) < v) {
        ++bits;
    }
    return bits;
}

// The stages, run by the test on the same input, to derive the floors of the scene.
struct stage_view {
    std::vector<polygon_piece> pieces;
    std::vector<filled_edge> filled;
    std::vector<filled_corner> corners;
    std::uint64_t diagonals = 0;
    std::uint64_t descents = 0;
    std::uint64_t erases = 0;
    std::uint64_t sort_floor = 0;
    fill_floor fill{};
};

} // namespace

namespace {

// The floors of the boundary (Emenda 12, a): every parcel, from the pieces alone.
fill_floor fill_floor_of(const std::vector<polygon_piece> &pieces) {
    const std::size_t m = pieces.size();
    fill_floor f;
    f.queue = m > 0 ? 2 * m - 1 : 0;
    std::size_t group = 0;
    for (std::size_t i = 0; i < m; ++i) {
        const bool opens = i == 0 || !same_point(pieces[i - 1].left, pieces[i].left);
        if (opens) {
            f.charge += 1;
            f.sorts += group > 0 ? group - 1 : 0;
            group = 0;
        }
        ++group;
    }
    f.sorts += group > 0 ? group - 1 : 0;
    f.tree = m;
    std::size_t active = 0;
    std::size_t active_nonvertical = 0;
    std::vector<std::pair<std::size_t, bool>> marks; // (piece, is_start), sorted below
    for (std::size_t i = 0; i < m; ++i) {
        marks.push_back({i, true});
        marks.push_back({i, false});
    }
    const auto at_of = [&pieces](std::pair<std::size_t, bool> e) {
        return e.second ? pieces[e.first].left : pieces[e.first].right;
    };
    std::sort(marks.begin(), marks.end(), [&](const auto &a, const auto &b) {
        const gltfx_vec2_world pa = at_of(a);
        const gltfx_vec2_world pb = at_of(b);
        if (!same_point(pa, pb)) {
            return glintfx::draw2d::point_before(pa, pb);
        }
        if (a.second != b.second) {
            return !a.second;
        }
        return a.first < b.first;
    });
    for (const auto &e : marks) {
        const bool nonvertical = pieces[e.first].left.x != pieces[e.first].right.x;
        if (e.second) {
            if (active > 0) {
                ++f.tree;
            }
            if (active_nonvertical > 0) {
                ++f.predicates;
            }
            ++active;
            active_nonvertical += nonvertical ? 1 : 0;
        } else {
            --active;
            active_nonvertical -= nonvertical ? 1 : 0;
        }
    }
    return f;
}

// The floors of the monotone partition (Emenda 16): the erases of the tree, the descents charged,
// and twice the diagonals of the sort.
void monotone_floors_of(stage_view &v) {
    for (const filled_corner &c : v.corners) {
        const filled_edge &in = v.filled[c.edge_in];
        const filled_edge &out = v.filled[c.edge_out];
        const gltfx_vec2_world p = same_point(in.left, c.at) ? in.right : in.left;
        const gltfx_vec2_world n = same_point(out.left, c.at) ? out.right : out.left;
        const bool pa = point_before(p, c.at);
        const bool na = point_before(n, c.at);
        const bool in_tree = in.filled_on_left;
        if (!pa && !na) {
            v.descents += exact_cross(p, c.at, c.at, n).sign < 0 ? 1 : 0;
        } else if (pa && na) {
            v.erases += in_tree ? 1 : 0;
            v.descents += exact_cross(p, c.at, c.at, n).sign < 0 ? 1 : 0;
        } else if (pa) {
            v.erases += in_tree ? 1 : 0;
        } else {
            ++v.descents;
        }
    }
}

// Runs the public stages of P4 to P6 on the scene, to derive the floors. The test's own calls are
// the source of the floors only: the call under test is the one of run().
stage_view stages_of(const scene &s, gltfx_fill_rule rule) {
    const batch_allocator alloc = default_batch_allocator();
    stage_view v;
    pod_buffer<polygon_edge> edges;
    static_cast<void>(glintfx::draw2d::build_polygon_edges(alloc, s.points, s.ends, edges));
    pod_buffer<polygon_piece> pieces;
    crossing_report cr;
    static_cast<void>(split_polygon_edges(alloc, edges, pieces, cr));
    v.pieces.assign(pieces.data, pieces.data + pieces.size);
    const boundary_input bi{std::span<const polygon_piece>{v.pieces}, rule};
    pod_buffer<filled_edge> fe;
    boundary_report br;
    static_cast<void>(fill_boundary(alloc, bi, fe, br));
    v.filled.assign(fe.data, fe.data + fe.size);
    v.fill = fill_floor_of(v.pieces);
    corner_report cor;
    pod_buffer<filled_corner> corners;
    static_cast<void>(
        find_filled_corners(alloc, std::span<const filled_edge>{v.filled}, corners, cor));
    v.corners.assign(corners.data, corners.data + corners.size);
    monotone_set set;
    monotone_report mr;
    static_cast<void>(partition_monotone(alloc,
                                         monotone_input{std::span<const filled_edge>{v.filled},
                                                        std::span<const filled_corner>{v.corners}},
                                         set, mr));
    v.diagonals = mr.diagonals;
    monotone_floors_of(v);
    alloc.release(edges.data);
    alloc.release(pieces.data);
    release_filled_edges(alloc, fe);
    release_filled_corners(alloc, corners);
    release_monotone_set(alloc, set);
    return v;
}

bool area_matches(const scene &s, const std::vector<gltfx_vec2_world> &tris);

// Checks the cost of one scene: the ceiling, the exact sum, every parcel above zero and above its
// floor. The convex scene also checks the area and the count (k - 2 triangles).
// The sums over the four scenes of this process (Emenda 33): the grid case, which runs last, checks
// them against the claims of the build.
std::uint64_t g_sum_n = 0;
std::uint64_t g_sum_k = 0;

// Emenda 33: the claims of the scene's size, n and k, are exact by build mode (the caller passes
// them through by_mode), so a scene at another size fails even when the subset is forced.
void scale_check(std::string_view name, const scene &s, gltfx_fill_rule rule, bool convex,
                 std::uint64_t expect_n, std::uint64_t expect_k) {
    const run_out r = run(s, rule);
    check(r.status == triangulation_status::ok, name);
    const triangulation_report &rep = r.rep;
    const std::uint64_t n = rep.n;
    const std::uint64_t k = rep.k;
    check(n == expect_n, name);
    check(k == expect_k, name);
    g_sum_n += n;
    g_sum_k += k;
    const std::uint64_t limit = 64 * (n + k) * ceil_log2_of(n + k + 2);
    const stage_view v = stages_of(s, rule);
    const std::uint64_t fill_floor_sum =
        v.fill.tree + v.fill.charge + v.fill.queue + v.fill.sorts + v.fill.predicates;
    const std::uint64_t mono_floor = v.erases + v.descents + 2 * v.diagonals;
    const std::uint64_t total =
        rep.crossing_cost + rep.fill_cost + rep.corner_cost + rep.monotone_cost + rep.triangle_cost;
    std::println("polygon_triangulation_test: custo {} n={} k={} crossing={} fill={} corner={} "
                 "monotone={} triangle={} total={} limite={} razao={:.3f} triangulos={} "
                 "piso_fill={} piso_mono={}",
                 name, n, k, rep.crossing_cost, rep.fill_cost, rep.corner_cost, rep.monotone_cost,
                 rep.triangle_cost, rep.cost, limit,
                 static_cast<double>(rep.cost) / static_cast<double>(n + k), rep.triangles,
                 fill_floor_sum, mono_floor);
    check(rep.cost == total, name);
    check(rep.cost > 0 && rep.cost <= limit, name);
    check(rep.crossing_cost > 0 && rep.crossing_cost >= n - 1, name);
    check(rep.fill_cost > 0 && rep.fill_cost >= fill_floor_sum, name);
    check(rep.corner_cost > 0 && rep.corner_cost >= v.corners.size(), name);
    check(rep.monotone_cost > 0 && rep.monotone_cost >= mono_floor, name);
    check(rep.triangle_cost > 0 && rep.triangle_cost >= rep.triangles, name);
    if (convex) {
        check(rep.triangles == n - 2, name);
        check(area_matches(s, r.tris), name);
    }
}

// The area of the convex contour in exact integers (the shoelace wraps modulo 2^64, and the true
// value fits), against the sum of 2 * area of the triangles.
bool area_matches(const scene &s, const std::vector<gltfx_vec2_world> &tris) {
    std::uint64_t shoelace = 0;
    const std::size_t n = s.points.size();
    for (std::size_t i = 0; i < n; ++i) {
        const gltfx_vec2_world a = s.points[i];
        const gltfx_vec2_world b = s.points[(i + 1) % n];
        shoelace += static_cast<std::uint64_t>(
            static_cast<std::int64_t>(a.x) * static_cast<std::int64_t>(b.y) -
            static_cast<std::int64_t>(b.x) * static_cast<std::int64_t>(a.y));
    }
    const auto signed_shoelace = static_cast<std::int64_t>(shoelace);
    std::int64_t twice = 0;
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        const gltfx_vec2_world a = tris[t];
        const gltfx_vec2_world b = tris[t + 1];
        const gltfx_vec2_world c = tris[t + 2];
        twice += static_cast<std::int64_t>(b.x - a.x) * static_cast<std::int64_t>(c.y - a.y) -
                 static_cast<std::int64_t>(b.y - a.y) * static_cast<std::int64_t>(c.x - a.x);
    }
    return twice == (signed_shoelace < 0 ? -signed_shoelace : signed_shoelace);
}

// Primitive vectors of the disk of radius R, sorted by angle: the edges of a strictly convex
// polygon with distinct directions, closed because the set is symmetric. Its coordinates stay
// within the perimeter, which is about 2^23 for R = 190.
scene convex_primitive(std::int64_t radius) {
    std::vector<std::pair<std::int64_t, std::int64_t>> vecs;
    for (std::int64_t a = -radius; a <= radius; ++a) {
        for (std::int64_t b = -radius; b <= radius; ++b) {
            if ((a != 0 || b != 0) && a * a + b * b <= radius * radius &&
                std::gcd(std::abs(a), std::abs(b)) == 1) {
                vecs.push_back({a, b});
            }
        }
    }
    const auto half = [](std::pair<std::int64_t, std::int64_t> v) {
        return (v.second < 0 || (v.second == 0 && v.first < 0)) ? 1 : 0;
    };
    std::sort(vecs.begin(), vecs.end(), [&](const auto &u, const auto &v) {
        if (half(u) != half(v)) {
            return half(u) < half(v);
        }
        return u.first * v.second - u.second * v.first > 0;
    });
    scene s;
    std::int64_t x = 0;
    std::int64_t y = 0;
    std::int64_t min_x = 0;
    std::int64_t min_y = 0;
    std::vector<std::pair<std::int64_t, std::int64_t>> pts;
    pts.reserve(vecs.size());
    for (const auto &v : vecs) {
        pts.push_back({x, y});
        x += v.first;
        y += v.second;
        min_x = std::min(min_x, x);
        min_y = std::min(min_y, y);
    }
    for (const auto &p : pts) {
        s.points.push_back(gltfx_vec2_world{static_cast<double>(p.first - min_x),
                                            static_cast<double>(p.second - min_y)});
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    return s;
}

// The edges of several contours, each one of `per` edges, as one scene.
scene scene_of_edges(const std::vector<polygon_edge> &list, std::size_t per) {
    scene s;
    for (std::size_t c = 0; c * per < list.size(); ++c) {
        for (std::size_t i = 0; i < per; ++i) {
            s.points.push_back(list[c * per + i].from);
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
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

// Thin bands, one contour of four edges each, all disjoint.
std::vector<polygon_edge> bands(std::int64_t count) {
    std::vector<polygon_edge> list;
    const double w = 1048576.0; // 2^20
    for (std::int64_t k = 0; k < count; ++k) {
        const auto y = static_cast<double>(2 * k);
        list.push_back(polygon_edge{{0, y}, {w, y}});
        list.push_back(polygon_edge{{w, y}, {w, y + 1}});
        list.push_back(polygon_edge{{w, y + 1}, {0, y + 1}});
        list.push_back(polygon_edge{{0, y + 1}, {0, y}});
    }
    return list;
}

// The grid of inclined strips: 128 strips of slope +1 crossed by 128 of slope -1, each pair in a
// few crossings (the count k is the sweep's own, and the test prints it).
scene inclined_grid(std::int64_t a, std::int64_t len) {
    scene s;
    for (std::int64_t i = 0; i < a; ++i) {
        const auto o = static_cast<double>(4 * i);
        const auto L = static_cast<double>(len);
        add_contour(s, {{0, o}, {L, o + L}, {L, o + L + 1}, {0, o + 1}});
    }
    for (std::int64_t j = 0; j < a; ++j) {
        const auto o = static_cast<double>(4 * j) + static_cast<double>(len);
        const auto L = static_cast<double>(len);
        add_contour(s, {{0, o}, {L, o - L}, {L, o - L + 1}, {0, o + 1}});
    }
    return s;
}

} // namespace

GLINTFX_TEST(triangulation_scale_convex) {
    std::println("{}",
                 k_built_under_asan
                     ? "modo sanitizer: subconjunto declarado, tamanho dividido por 16 em cada cena"
                     : "modo completo: tamanho cheio");
    scale_check("convexo_2^16", convex_primitive(k_sanitizer_subset ? 48 : 190),
                gltfx_fill_rule::nonzero, true, by_mode<std::uint64_t>(68896, 4392), 0);
    std::println("polygon_triangulation_test: casos={}", checks);
}

GLINTFX_TEST(triangulation_scale_comb) {
    const std::vector<polygon_edge> list = comb_teeth(k_sanitizer_subset ? 1024 : 16384);
    scene s;
    for (const polygon_edge &e : list) {
        s.points.push_back(e.from);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    scale_check("pente_2^14", s, gltfx_fill_rule::nonzero, false,
                by_mode<std::uint64_t>(65539, 4099), 0);
    std::println("polygon_triangulation_test: casos={}", checks);
}

GLINTFX_TEST(triangulation_scale_bands) {
    scale_check("faixas_2^13", scene_of_edges(bands(k_sanitizer_subset ? 512 : 8192), 4),
                gltfx_fill_rule::nonzero, false, by_mode<std::uint64_t>(32768, 2048), 0);
    std::println("polygon_triangulation_test: casos={}", checks);
}

GLINTFX_TEST(triangulation_scale_grid) {
    scale_check("grade_inclinada_128x128", inclined_grid(k_sanitizer_subset ? 32 : 128, 1024),
                gltfx_fill_rule::nonzero, false, by_mode<std::uint64_t>(1024, 256),
                by_mode<std::uint64_t>(65536, 4096));
    // Emenda 33: the sums of the four scenes, n and k, exact by build mode.
    check(g_sum_n == by_mode<std::uint64_t>(168227, 10795), "soma_das_cenas_n");
    check(g_sum_k == by_mode<std::uint64_t>(65536, 4096), "soma_das_cenas_k");
    std::println("polygon_triangulation_test: casos={}", checks);
    // The exact floor of the cases (Emenda 33): 44 under both modes, 34 of Emenda 32 plus the two
    // claims of each scene (eight) and the two sums.
    if (checks != 44) {
        std::println("polygon_triangulation_test: FALHOU piso de casos, {} em vez de 44", checks);
    }
    GLINTFX_CHECK(checks == 44);
}
