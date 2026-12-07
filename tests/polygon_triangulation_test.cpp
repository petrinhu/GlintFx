// SPDX-License-Identifier: AGPL-3.0-or-later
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
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>
#include <initializer_list>
#include <numeric>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// polygon_triangulation_test - R2D-FILL-POLYGON, P7 (Emenda 19): the whole pipeline of one call.
// The oracle reads the input contours only: the winding of a point is counted on them, and the
// triangles are judged against it (cover, conformity, overlap, orientation, count). The floors
// of each parcel come from the scene, by running the public stages of P4 to P6 on the same input.
namespace {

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
using glintfx::draw2d::filled_by_rule;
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
using glintfx::draw2d::release_triangle_points;
using glintfx::draw2d::same_point;
using glintfx::draw2d::split_polygon_edges;
using glintfx::draw2d::triangulate_polygon;
using glintfx::draw2d::triangulation_input;
using glintfx::draw2d::triangulation_report;
using glintfx::draw2d::triangulation_status;

int g_checks = 0;

// Samples per cover check: 4096 on the cases by hand, 512 on the random family (its 400 scenes).
int g_cover_samples = 4096;

void check(bool ok, std::string_view name) {
    ++g_checks;
    if (!ok) {
        std::println("polygon_triangulation_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// A scene: contours as the points of all of them, and the exclusive end of each contour.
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

// The input edges read from the contours, each one closing to its first point (the oracle's own).
std::vector<polygon_edge> edges_of(const scene &s) {
    std::vector<polygon_edge> list;
    std::size_t first = 0;
    for (std::uint32_t end : s.ends) {
        for (std::size_t i = first; i < end; ++i) {
            const std::size_t next = i + 1 < end ? i + 1 : first;
            list.push_back(polygon_edge{s.points[i], s.points[next]});
        }
        first = end;
    }
    return list;
}

// The winding of p on the input edges (Sunday's count, exact on the signs).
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

std::int64_t winding_of(const std::vector<polygon_edge> &edges, gltfx_vec2_world p) {
    std::int64_t total = 0;
    for (const polygon_edge &e : edges) {
        total += edge_sunday(e, p);
    }
    return total;
}

// The output of one call, copied out of the buffer.
struct run_out {
    triangulation_status status = triangulation_status::fault;
    triangulation_report rep{};
    std::vector<gltfx_vec2_world> tris; // three positions per triangle, counterclockwise
};

std::vector<gltfx_vec2_world> copy_of(const pod_buffer<gltfx_vec2_world> &buffer) {
    if (buffer.data == nullptr) {
        return {};
    }
    return std::vector<gltfx_vec2_world>(buffer.data, buffer.data + buffer.size);
}

run_out run(const scene &s, gltfx_fill_rule rule) {
    pod_buffer<gltfx_vec2_world> out;
    run_out r;
    const triangulation_input in{std::span<const gltfx_vec2_world>{s.points},
                                 std::span<const std::uint32_t>{s.ends}, rule};
    r.status = triangulate_polygon(default_batch_allocator(), in, out, r.rep);
    r.tris = copy_of(out);
    release_triangle_points(default_batch_allocator(), out);
    return r;
}

// ---- the oracle ---------------------------------------------------------------------------

// Counterclockwise sign of a, b, p: the exact cross product (b - a) x (p - a).
int turn(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world p) {
    return exact_cross(a, b, a, p).sign;
}

// T1: every triangle is strictly counterclockwise, and has three distinct points.
bool check_orientation(const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    bool ok = tris.size() % 3 == 0;
    for (std::size_t t = 0; ok && t < tris.size(); t += 3) {
        ok = turn(tris[t], tris[t + 1], tris[t + 2]) > 0;
    }
    check(ok, name);
    return ok;
}

// T3: no vertex of a triangle lies in the open interior of an edge of another triangle.
bool check_t_junctions(const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    const std::size_t count = tris.size() / 3;
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t v = 0; v < 3; ++v) {
            const gltfx_vec2_world p = tris[3 * i + v];
            for (std::size_t j = 0; j < count; ++j) {
                if (j == i) {
                    continue;
                }
                for (std::size_t e = 0; e < 3; ++e) {
                    const gltfx_vec2_world a = tris[3 * j + e];
                    const gltfx_vec2_world b = tris[3 * j + (e + 1) % 3];
                    if (turn(a, b, p) != 0) {
                        continue;
                    }
                    const double dot_a = (p.x - a.x) * (b.x - a.x) + (p.y - a.y) * (b.y - a.y);
                    const double dot_b = (p.x - b.x) * (a.x - b.x) + (p.y - b.y) * (a.y - b.y);
                    if (dot_a > 0 && dot_b > 0) {
                        check(false, name);
                        return false;
                    }
                }
            }
        }
    }
    check(true, name);
    return true;
}

// T6: no two triangles overlap in their interiors, by the separating axis of the six edges (exact
// signs, touching allowed). Brute force, so it is run on the small scenes only.
bool separated_by_edge_of(const std::vector<gltfx_vec2_world> &tris, std::size_t a, std::size_t b) {
    for (std::size_t e = 0; e < 3; ++e) {
        const gltfx_vec2_world p = tris[3 * a + e];
        const gltfx_vec2_world q = tris[3 * a + (e + 1) % 3];
        bool all_outside = true;
        for (std::size_t v = 0; v < 3 && all_outside; ++v) {
            all_outside = turn(p, q, tris[3 * b + v]) <= 0;
        }
        if (all_outside) {
            return true;
        }
    }
    return false;
}

bool check_overlap(const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    const std::size_t count = tris.size() / 3;
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t j = i + 1; j < count; ++j) {
            if (!separated_by_edge_of(tris, i, j) && !separated_by_edge_of(tris, j, i)) {
                check(false, name);
                return false;
            }
        }
    }
    check(true, name);
    return true;
}

double dist_to_segment(gltfx_vec2_world p, gltfx_vec2_world a, gltfx_vec2_world b) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double len2 = dx * dx + dy * dy;
    double t = 0;
    if (len2 > 0) {
        t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0, 1.0);
    }
    const double qx = a.x + t * dx - p.x;
    const double qy = a.y + t * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

// T5: cover. A sample inside the filled set is in exactly one triangle, and a sample outside it in
// none. Samples near an input edge or a triangle edge are skipped and counted; more than 10% of
// skips fails the check.
struct cover_counts {
    std::size_t samples = 0;
    std::size_t skipped = 0;
};

bool sample_is_clean(gltfx_vec2_world p, const std::vector<polygon_edge> &edges,
                     const std::vector<gltfx_vec2_world> &tris) {
    for (const polygon_edge &e : edges) {
        if (dist_to_segment(p, e.from, e.to) < 1e-6) {
            return false;
        }
    }
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        for (std::size_t e = 0; e < 3; ++e) {
            const gltfx_vec2_world a = tris[t + e];
            const gltfx_vec2_world b = tris[t + (e + 1) % 3];
            if (turn(a, b, p) == 0 || dist_to_segment(p, a, b) < 1e-9) {
                return false;
            }
        }
    }
    return true;
}

int containing_triangles(gltfx_vec2_world p, const std::vector<gltfx_vec2_world> &tris) {
    int inside = 0;
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        if (turn(tris[t], tris[t + 1], p) > 0 && turn(tris[t + 1], tris[t + 2], p) > 0 &&
            turn(tris[t + 2], tris[t], p) > 0) {
            ++inside;
        }
    }
    return inside;
}

cover_counts check_cover(const scene &s, gltfx_fill_rule rule,
                         const std::vector<gltfx_vec2_world> &tris, std::uint64_t seed,
                         std::string_view name) {
    const std::vector<polygon_edge> edges = edges_of(s);
    double x0 = s.points[0].x;
    double x1 = x0;
    double y0 = s.points[0].y;
    double y1 = y0;
    for (gltfx_vec2_world p : s.points) {
        x0 = std::min(x0, p.x);
        x1 = std::max(x1, p.x);
        y0 = std::min(y0, p.y);
        y1 = std::max(y1, p.y);
    }
    cover_counts c;
    std::uint64_t state = seed;
    const auto unit = [&state]() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<double>(state >> 11) / 9007199254740992.0;
    };
    for (int i = 0; i < g_cover_samples; ++i) {
        const gltfx_vec2_world p{x0 + unit() * (x1 - x0), y0 + unit() * (y1 - y0)};
        if (!sample_is_clean(p, edges, tris)) {
            ++c.skipped;
            continue;
        }
        ++c.samples;
        const bool painted = filled_by_rule(winding_of(edges, p), rule);
        const int inside = containing_triangles(p, tris);
        check(inside == (painted ? 1 : 0), name);
    }
    check(c.skipped * 10 <= static_cast<std::size_t>(g_cover_samples), name);
    std::println("polygon_triangulation_test: amostras {} puladas {}", c.samples, c.skipped);
    return c;
}

// T4: conformity. A directed edge of a triangle with no twin in another triangle is on the boundary
// of the painted set: the painted side is on its left, and the other side is not painted.
bool check_conformity(const scene &s, gltfx_fill_rule rule,
                      const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    const std::vector<polygon_edge> edges = edges_of(s);
    const std::size_t count = tris.size() / 3;
    for (std::size_t t = 0; t < count; ++t) {
        for (std::size_t e = 0; e < 3; ++e) {
            const gltfx_vec2_world a = tris[3 * t + e];
            const gltfx_vec2_world b = tris[3 * t + (e + 1) % 3];
            bool twin = false;
            for (std::size_t u = 0; u < count && !twin; ++u) {
                for (std::size_t f = 0; f < 3 && !twin; ++f) {
                    const gltfx_vec2_world c = tris[3 * u + f];
                    const gltfx_vec2_world d = tris[3 * u + (f + 1) % 3];
                    twin = (c.x == b.x && c.y == b.y && d.x == a.x && d.y == a.y);
                }
            }
            if (twin) {
                continue;
            }
            const double mx = (a.x + b.x) / 2;
            const double my = (a.y + b.y) / 2;
            const double len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
            const double nx = -(b.y - a.y) / len * 1e-4;
            const double ny = (b.x - a.x) / len * 1e-4;
            const bool left = filled_by_rule(winding_of(edges, {mx + nx, my + ny}), rule);
            const bool right = filled_by_rule(winding_of(edges, {mx - nx, my - ny}), rule);
            check(left && !right, name);
        }
    }
    return true;
}

// The whole oracle of one scene under one rule, on the triangles of the call.
void oracle(const scene &s, gltfx_fill_rule rule, const run_out &r, std::uint64_t seed,
            std::string_view name) {
    check(r.status == triangulation_status::ok, name);
    check(check_orientation(r.tris, name), name);
    check(check_t_junctions(r.tris, name), name);
    check(check_overlap(r.tris, name), name);
    check_cover(s, rule, r.tris, seed, name);
    check_conformity(s, rule, r.tris, name);
}

// ---- the cases by hand ------------------------------------------------------------------

scene scene_of(std::initializer_list<std::initializer_list<gltfx_vec2_world>> contours) {
    scene s;
    for (const auto &c : contours) {
        for (gltfx_vec2_world p : c) {
            s.points.push_back(p);
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

void by_hand(std::string_view name, const scene &s, gltfx_fill_rule rule, std::size_t triangles) {
    const run_out r = run(s, rule);
    oracle(s, rule, r, 0x9e3779b97f4a7c15ULL, name);
    check(r.rep.triangles == triangles, name);
    check(r.tris.size() == 3 * triangles, name);
    std::println("polygon_triangulation_test: caso {} triangulos={} custo={}", name,
                 r.rep.triangles, r.rep.cost);
}

} // namespace

GLINTFX_TEST(triangulation_triangle) {
    by_hand("triangulo", scene_of({{{0, 0}, {4, 0}, {0, 3}}}), gltfx_fill_rule::nonzero, 1);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_square) {
    by_hand("quadrado", scene_of({{{0, 0}, {4, 0}, {4, 4}, {0, 4}}}), gltfx_fill_rule::nonzero, 2);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_arrow) {
    by_hand("seta_concava", scene_of({{{0, 0}, {4, 2}, {8, 0}, {4, 8}}}), gltfx_fill_rule::nonzero,
            2);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_hole) {
    const scene s = scene_of({{{0, 0}, {8, 0}, {8, 8}, {0, 8}}, {{2, 2}, {2, 6}, {6, 6}, {6, 2}}});
    // n + 2h - 2 = 8 + 2 - 2 = 8 triangles for a square with one hole and no extra points.
    by_hand("quadrado_com_furo_nonzero", s, gltfx_fill_rule::nonzero, 8);
    by_hand("quadrado_com_furo_evenodd", s, gltfx_fill_rule::even_odd, 8);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_star) {
    // The pentagram {5/2}: the centre is filled by nonzero and empty by even_odd.
    // The vertices of the regular pentagon in the order of the star {5/2}: 0, 2, 4, 1, 3.
    const scene s = scene_of({{{0, 10}, {6, -8}, {-9, 3}, {9, 3}, {-6, -8}}});
    const run_out full = run(s, gltfx_fill_rule::nonzero);
    const run_out hollow = run(s, gltfx_fill_rule::even_odd);
    oracle(s, gltfx_fill_rule::nonzero, full, 0x1234ULL, "estrela_nonzero");
    oracle(s, gltfx_fill_rule::even_odd, hollow, 0x5678ULL, "estrela_evenodd");
    std::println("polygon_triangulation_test: estrela nonzero={} evenodd={}", full.rep.triangles,
                 hollow.rep.triangles);
    check(full.rep.triangles > 0 && hollow.rep.triangles > 0, "estrela_nao_vazia");
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_pinch) {
    // A bowtie: the two triangles meet at one point. Each rule fills one of the two lobes.
    const scene s = scene_of({{{0, 0}, {4, 4}, {4, 0}, {0, 4}}});
    by_hand("gravata_nonzero", s, gltfx_fill_rule::nonzero, 2);
    by_hand("gravata_evenodd", s, gltfx_fill_rule::even_odd, 2);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_two_holes_touch) {
    // Two holes touch at (4, 4): the pinch of the boundary is a point of degree four.
    const scene s = scene_of({{{0, 0}, {10, 0}, {10, 10}, {0, 10}},
                              {{1, 1}, {1, 4}, {4, 4}, {4, 1}},
                              {{4, 4}, {4, 7}, {7, 7}, {7, 4}}});
    const run_out r = run(s, gltfx_fill_rule::nonzero);
    oracle(s, gltfx_fill_rule::nonzero, r, 0x2468ULL, "dois_furos_se_tocam");
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_hole_touches_outline) {
    const scene s =
        scene_of({{{0, 0}, {10, 0}, {10, 10}, {0, 10}}, {{0, 2}, {0, 5}, {4, 5}, {4, 2}}});
    const run_out r = run(s, gltfx_fill_rule::nonzero);
    oracle(s, gltfx_fill_rule::nonzero, r, 0x1357ULL, "furo_encosta_no_contorno");
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_repeated_contour_evenodd) {
    // The same square twice, with even_odd: the winding is 2, so nothing is painted. The call is ok
    // and writes no triangle.
    const scene s = scene_of({{{0, 0}, {4, 0}, {4, 4}, {0, 4}}, {{0, 0}, {4, 0}, {4, 4}, {0, 4}}});
    const run_out r = run(s, gltfx_fill_rule::even_odd);
    check(r.status == triangulation_status::ok, "contorno_repetido_evenodd_ok");
    check(r.rep.triangles == 0 && r.tris.empty(), "contorno_repetido_evenodd_vazio");
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

// ---- scale: the cost ceiling and the floors of each parcel ------------------------------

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
void scale_check(std::string_view name, const scene &s, gltfx_fill_rule rule, bool convex) {
    const run_out r = run(s, rule);
    check(r.status == triangulation_status::ok, name);
    const triangulation_report &rep = r.rep;
    const std::uint64_t n = rep.n;
    const std::uint64_t k = rep.k;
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
    scale_check("convexo_2^16", convex_primitive(190), gltfx_fill_rule::nonzero, true);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_scale_comb) {
    const std::vector<polygon_edge> list = comb_teeth(16384);
    scene s;
    for (const polygon_edge &e : list) {
        s.points.push_back(e.from);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    scale_check("pente_2^14", s, gltfx_fill_rule::nonzero, false);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_scale_bands) {
    scale_check("faixas_2^13", scene_of_edges(bands(8192), 4), gltfx_fill_rule::nonzero, false);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_scale_grid) {
    scale_check("grade_inclinada_128x128", inclined_grid(128, 1024), gltfx_fill_rule::nonzero,
                false);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_scale_refusal) {
    // A star {N/M} with near-diameter chords crosses itself far beyond the internal ceiling: the
    // call is refused, the parcels after the sweep are zero, and the sweep's own parcel is bounded.
    const std::int64_t N = 1280;
    const std::int64_t M = 639;
    scene s;
    for (std::int64_t i = 0; i < N; ++i) {
        const double angle = 2.0 * 3.14159265358979323846 * static_cast<double>((M * i) % N) /
                             static_cast<double>(N);
        s.points.push_back(gltfx_vec2_world{std::round(4096.0 * std::cos(angle)),
                                            std::round(4096.0 * std::sin(angle))});
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    const run_out r = run(s, gltfx_fill_rule::nonzero);
    check(r.status == triangulation_status::too_many_crossings, "estrela_acima_do_teto");
    const std::uint64_t n = r.rep.n;
    const std::uint64_t K = glintfx::draw2d::k_polygon_internal_crossing_ceiling;
    const std::uint64_t limit = 64 * (n + K) * ceil_log2_of(n + K + 2);
    check(r.rep.crossing_cost <= limit, "estrela_teto_da_varredura");
    check(r.rep.fill_cost == 0 && r.rep.corner_cost == 0 && r.rep.monotone_cost == 0 &&
              r.rep.triangle_cost == 0 && r.rep.triangles == 0 && r.tris.empty(),
          "estrela_parcelas_seguintes_zero");
    std::println("polygon_triangulation_test: recusa n={} k={} crossing={} limite={} teto={}", n,
                 r.rep.k, r.rep.crossing_cost, limit, K);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

GLINTFX_TEST(triangulation_hostile_floats) {
    // The float extremes of the input (the positions the batch transform gives). Nothing that comes
    // out may be NaN or infinite, and every output position must be a float held exactly.
    const auto f = [](float v) { return static_cast<double>(v); };
    const std::vector<scene> cases = {
        scene_of({{{f(1.7e38f), 0}, {0, f(1.7e38f)}, {f(-1.7e38f), f(-1.7e38f)}}}),
        scene_of({{{f(1e-45f), 0}, {0, f(1e-45f)}, {f(1e-38f), f(1e-38f)}}}),
        scene_of({{{f(1e-38f), 0}, {f(1e38f), 0}, {0, f(1e38f)}, {f(1e-45f), f(1e-45f)}}}),
    };
    for (const scene &s : cases) {
        const run_out r = run(s, gltfx_fill_rule::nonzero);
        check(r.status == triangulation_status::ok ||
                  r.status == triangulation_status::too_many_crossings,
              "float_extremo_status");
        for (gltfx_vec2_world p : r.tris) {
            check(std::isfinite(p.x) && std::isfinite(p.y), "float_extremo_finito");
            check(static_cast<double>(static_cast<float>(p.x)) == p.x &&
                      static_cast<double>(static_cast<float>(p.y)) == p.y,
                  "float_extremo_exato");
        }
    }
    // The family of D-WP1-0225: float positions far from the origin (multiples of 2^16 up to 2^40,
    // each one a float), with contours that cross themselves. The crossing points are rounded to
    // float by the sweep, so every output position must still be a float held exactly.
    std::uint64_t state = 0x2545f4914f6cdd1dULL;
    const auto draw = [&state]() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return state >> 33;
    };
    for (int seed = 0; seed < 50; ++seed) {
        scene s;
        const std::uint64_t n = 3 + draw() % 4;
        for (std::uint64_t i = 0; i < n; ++i) {
            const double x = static_cast<double>(draw() % (1u << 24)) * 65536.0;
            const double y = static_cast<double>(draw() % (1u << 24)) * 65536.0;
            s.points.push_back(gltfx_vec2_world{x, y});
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
        const run_out r = run(s, gltfx_fill_rule::nonzero);
        check(r.status == triangulation_status::ok ||
                  r.status == triangulation_status::too_many_crossings,
              "d0225_status");
        for (gltfx_vec2_world p : r.tris) {
            check(std::isfinite(p.x) && std::isfinite(p.y), "d0225_finito");
            check(static_cast<double>(static_cast<float>(p.x)) == p.x &&
                      static_cast<double>(static_cast<float>(p.y)) == p.y,
                  "d0225_exato");
        }
    }
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

namespace {

// The counted allocator of the armed test: every block it gives is counted, and the call number
// g_fail_at is refused. g_live_blocks must be zero after every refused call and after the release.
std::size_t g_fail_at = static_cast<std::size_t>(-1);
std::size_t g_calls = 0;
std::size_t g_live_blocks = 0;

void *counted_reallocate(void *block, std::size_t bytes) noexcept {
    const std::size_t call = g_calls++;
    if (call == g_fail_at) {
        return nullptr;
    }
    void *grown = std::realloc(block, bytes);
    if (grown != nullptr && block == nullptr) {
        ++g_live_blocks;
    }
    return grown;
}

void counted_release(void *block) noexcept {
    if (block != nullptr) {
        --g_live_blocks;
        std::free(block);
    }
}

batch_allocator counted_allocator() noexcept {
    return batch_allocator{&counted_reallocate, &counted_release};
}

} // namespace

GLINTFX_TEST(triangulation_out_of_memory_armed) {
    // The square with a hole reaches all five stages. Each allocation point is armed in turn; each
    // refused run must return out_of_memory, leave the buffer empty and give every block back.
    const scene s = scene_of({{{0, 0}, {8, 0}, {8, 8}, {0, 8}}, {{2, 2}, {2, 6}, {6, 6}, {6, 2}}});
    const triangulation_input in{std::span<const gltfx_vec2_world>{s.points},
                                 std::span<const std::uint32_t>{s.ends}, gltfx_fill_rule::nonzero};
    std::size_t armed = 0;
    for (std::size_t i = 0;; ++i) {
        g_calls = 0;
        g_fail_at = i;
        g_live_blocks = 0;
        pod_buffer<gltfx_vec2_world> out;
        triangulation_report rep{};
        const triangulation_status st = triangulate_polygon(counted_allocator(), in, out, rep);
        const bool reached = g_calls > i;
        if (!reached) {
            check(st == triangulation_status::ok, "memoria_armada_ok");
            release_triangle_points(counted_allocator(), out);
            check(g_live_blocks == 0, "memoria_armada_liberado");
            break;
        }
        check(st == triangulation_status::out_of_memory, "memoria_armada_status");
        check(out.size == 0 && out.data == nullptr, "memoria_armada_buffer");
        check(g_live_blocks == 0, "memoria_armada_blocos");
        ++armed;
    }
    g_fail_at = static_cast<std::size_t>(-1);
    check(armed > 0, "memoria_armada_pontos_zero_reprova");
    std::println("polygon_triangulation_test: memoria pontos_armados={}", armed);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}

namespace {

// The generator of the random families: a fixed seed, one step of a 64-bit LCG per draw.
std::uint64_t next_draw(std::uint64_t &state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state >> 33;
}

// Random star-shaped contours: one to three contours of three to 64 points, each simple, around a
// random centre, with integer coordinates in [-1024, 1024]. Their triangulation stays small, so the
// brute-force oracle (quadratic in the triangles) closes in the time of the suite.
scene star_scene(std::uint64_t &state) {
    scene s;
    const std::uint64_t contours = 1 + next_draw(state) % 3;
    for (std::uint64_t c = 0; c < contours; ++c) {
        const std::uint64_t n = 3 + next_draw(state) % 62;
        const auto cx =
            static_cast<double>(static_cast<std::int64_t>(next_draw(state) % 801) - 400);
        const auto cy =
            static_cast<double>(static_cast<std::int64_t>(next_draw(state) % 801) - 400);
        for (std::uint64_t i = 0; i < n; ++i) {
            const double angle =
                2.0 * 3.14159265358979323846 *
                (static_cast<double>(i) + 0.25 * static_cast<double>(next_draw(state) % 4)) /
                static_cast<double>(n);
            const double radius = 32.0 + static_cast<double>(next_draw(state) % 481);
            s.points.push_back(gltfx_vec2_world{std::round(cx + radius * std::cos(angle)),
                                                std::round(cy + radius * std::sin(angle))});
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

// Random self-crossing contours of three to 12 points, in [-1024, 1024]: they exercise the sweep,
// and their triangulation is kept small enough for the oracle.
scene tangle_scene(std::uint64_t &state) {
    scene s;
    const std::uint64_t contours = 1 + next_draw(state) % 3;
    for (std::uint64_t c = 0; c < contours; ++c) {
        const std::uint64_t n = 3 + next_draw(state) % 10;
        for (std::uint64_t i = 0; i < n; ++i) {
            const auto x = static_cast<std::int64_t>(next_draw(state) % 2049) - 1024;
            const auto y = static_cast<std::int64_t>(next_draw(state) % 2049) - 1024;
            s.points.push_back(gltfx_vec2_world{static_cast<double>(x), static_cast<double>(y)});
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

} // namespace

namespace {

// FNV-1a over the triangles: the count, then the bit pattern of every position, in order. Only
// integers feed it, so the digest does not depend on the standard library of the platform.
std::uint64_t fnv_of(const run_out &r) {
    std::uint64_t h = 14695981039346656037ULL;
    const auto mix = [&h](std::uint64_t v) {
        for (int i = 0; i < 8; ++i) {
            h ^= (v >> (8U * static_cast<unsigned>(i))) & 0xffULL;
            h *= 1099511628211ULL;
        }
    };
    mix(r.rep.triangles);
    for (gltfx_vec2_world p : r.tris) {
        mix(std::bit_cast<std::uint64_t>(p.x));
        mix(std::bit_cast<std::uint64_t>(p.y));
    }
    return h;
}

// The anchor of each seed of the random family: the value observed on the first Linux leg (the
// digest of the triangle count and the bits of the positions), per seed and per family. It proves
// that every leg gives the same triangles; it does not prove them correct (the oracle does that).
// The Windows leg must give the same values.
constexpr std::array<std::uint64_t, 800> k_random_anchor = {
    1457290603713277955ULL,  1457290603713277955ULL,  3398008362354513437ULL,
    7695328010643999870ULL,  11749997576423555573ULL, 11749997576423555573ULL,
    1955093937433159624ULL,  1955093937433159624ULL,  14335705639683675052ULL,
    15494996571435541558ULL, 806379878416538316ULL,   3683743747720004652ULL,
    1857306767151736623ULL,  3226988508226314925ULL,  14797673097392602003ULL,
    14797673097392602003ULL, 2534593394945187063ULL,  3757784058132668723ULL,
    6857171514569515139ULL,  6857171514569515139ULL,  14592455508220222640ULL,
    8772762461488826341ULL,  7703645159266549130ULL,  12155110685645966656ULL,
    2482140275110160600ULL,  7611361212370431348ULL,  3291350528824686941ULL,
    3291350528824686941ULL,  11971850777396081527ULL, 11971850777396081527ULL,
    6637851409533126628ULL,  6343943352228963139ULL,  7316819983532700080ULL,
    2623179169346731339ULL,  10082164815932453752ULL, 10082164815932453752ULL,
    14176695656808442507ULL, 14176695656808442507ULL, 4155392056520122181ULL,
    39535873986017216ULL,    4168591104483933564ULL,  4168591104483933564ULL,
    7793490755781425400ULL,  7793490755781425400ULL,  17625941147059380463ULL,
    6940540577123288467ULL,  3889484163654129096ULL,  2931850440819124353ULL,
    14703850643839093401ULL, 13502060215296490471ULL, 10932327600621403635ULL,
    10932327600621403635ULL, 17199493658735280500ULL, 17199493658735280500ULL,
    12217876834755370997ULL, 9569102560757249181ULL,  16667010079659506753ULL,
    3620852535722675348ULL,  3462905411737942252ULL,  3462905411737942252ULL,
    16566702907084965036ULL, 16566702907084965036ULL, 13924132863550970793ULL,
    13924132863550970793ULL, 5466654585811783100ULL,  5466654585811783100ULL,
    13224947380052342270ULL, 10059887954941844771ULL, 12856415175162381412ULL,
    17847254555322245250ULL, 12367102722449387793ULL, 4963326144438962060ULL,
    16103300963711531166ULL, 16103300963711531166ULL, 16258799053938947031ULL,
    16258799053938947031ULL, 12708307811918123709ULL, 17616603615247545121ULL,
    7358658417609815054ULL,  8975066606982651826ULL,  5611316069922691512ULL,
    4736509753456011225ULL,  14895960886876849047ULL, 14895960886876849047ULL,
    15698429159462638905ULL, 14047966744486029596ULL, 4252786180334803979ULL,
    4252786180334803979ULL,  7235989153785819321ULL,  7235989153785819321ULL,
    1680250233091798069ULL,  1576858124360302121ULL,  13143861500818970245ULL,
    13212544137913243829ULL, 2214969314032750678ULL,  12049795396778538266ULL,
    1350209512854264557ULL,  1350209512854264557ULL,  1614313280258368894ULL,
    1614313280258368894ULL,  9273761633576150827ULL,  9273761633576150827ULL,
    8655796515338659477ULL,  8815372453456823922ULL,  5766210875902901639ULL,
    16814335226795905482ULL, 3873503153545767157ULL,  18006567907341489290ULL,
    7453162936356053949ULL,  7453162936356053949ULL,  385231332803484838ULL,
    385231332803484838ULL,   5269577171887607644ULL,  5090423062339724098ULL,
    13934347554329345699ULL, 10595628506777998995ULL, 8633067239109825401ULL,
    2126705841851682120ULL,  6076344813009992987ULL,  6076344813009992987ULL,
    1332779705425641057ULL,  18277993097973635993ULL, 14913176693849690300ULL,
    14913176693849690300ULL, 13695481022991070094ULL, 13695481022991070094ULL,
    6163892078980318808ULL,  5901902262098111953ULL,  990280117435901383ULL,
    6795450449534336238ULL,  13199532761432520658ULL, 122929913966943881ULL,
    2091009259731574766ULL,  2091009259731574766ULL,  16619292586713740202ULL,
    16619292586713740202ULL, 3934971265648621074ULL,  17183951911726788974ULL,
    6552659503474562102ULL,  16172819964394942146ULL, 8229196187648205648ULL,
    9505532503081905416ULL,  954514731972967626ULL,   10788380836254694433ULL,
    6767441897910294214ULL,  6767441897910294214ULL,  4403646935939810548ULL,
    4403646935939810548ULL,  531308376598694773ULL,   16012951158052513897ULL,
    6723397389168262948ULL,  4016533899807105237ULL,  12657493275490452048ULL,
    12539659314971076350ULL, 15174959560369677609ULL, 15174959560369677609ULL,
    10410213702631941801ULL, 10410213702631941801ULL, 17515558806065258613ULL,
    7107940323735581814ULL,  1972050620278246193ULL,  6804768432086415706ULL,
    7622688354543681669ULL,  6969466773283152777ULL,  3398160495988939331ULL,
    9491214869554361143ULL,  8443906258048416573ULL,  11420168122879932347ULL,
    9390965278125106788ULL,  9390965278125106788ULL,  2457314877338660908ULL,
    2457314877338660908ULL,  15095187736411219893ULL, 6216344088841055199ULL,
    8895901025501254150ULL,  8482574552386353413ULL,  18257349118484963213ULL,
    3538262056500173491ULL,  522590802559036064ULL,   522590802559036064ULL,
    8331176104928828484ULL,  8331176104928828484ULL,  1958449706083116446ULL,
    1958449706083116446ULL,  12459683279793955438ULL, 14286176267317284374ULL,
    4816513109991797391ULL,  812445124929663530ULL,   7804275373419661373ULL,
    7804275373419661373ULL,  9536853026704701996ULL,  9536853026704701996ULL,
    16338568316952297546ULL, 16338568316952297546ULL, 80434651789650710ULL,
    4095091431423610364ULL,  17686303744498247503ULL, 13447235071593906570ULL,
    1517970740087275677ULL,  11010767244093457157ULL, 17144240149740418787ULL,
    17144240149740418787ULL, 3026952018501868483ULL,  3026952018501868483ULL,
    7139689836976111260ULL,  7139689836976111260ULL,  10086258592189506277ULL,
    10086258592189506277ULL, 9378993432434790259ULL,  13740290498088983477ULL,
    13367146431753603957ULL, 13367146431753603957ULL, 4590911502580732241ULL,
    12552281019834501601ULL, 11920041495610708044ULL, 11920041495610708044ULL,
    17415955343720240951ULL, 17415955343720240951ULL, 14371780514621950320ULL,
    16409891742859471831ULL, 18439714703268587377ULL, 12929673725597017167ULL,
    12887875911875416858ULL, 4909056679400787380ULL,  4292587441984306132ULL,
    847015451571077024ULL,   13364721705067367717ULL, 13364721705067367717ULL,
    12558806516169341441ULL, 12558806516169341441ULL, 17367633901583653826ULL,
    9918316196153160577ULL,  11821613717129267820ULL, 13599889472774081144ULL,
    16260197615280299549ULL, 11599115792313897847ULL, 1286438854934793032ULL,
    1286438854934793032ULL,  11903153628757741874ULL, 11903153628757741874ULL,
    15731882945958911244ULL, 12685587802165887376ULL, 1624493791523374688ULL,
    4258558026206067767ULL,  4138154687901573308ULL,  14348926036684296859ULL,
    9463668623976393509ULL,  16167320016986659608ULL, 6410649629781664450ULL,
    5652465275766580855ULL,  3157810842620813528ULL,  3157810842620813528ULL,
    4541877455194591246ULL,  4541877455194591246ULL,  1526826418949889216ULL,
    14616222535472729627ULL, 4051018841259523598ULL,  3836949734719848018ULL,
    15381594336823222527ULL, 15381594336823222527ULL, 8890630332764798627ULL,
    8890630332764798627ULL,  3354241282729634667ULL,  3354241282729634667ULL,
    2794530442334053394ULL,  2794530442334053394ULL,  1203682230041891470ULL,
    5136034365486660827ULL,  3885088939985793912ULL,  14546570294960614924ULL,
    10882622031438787911ULL, 8779802303803897676ULL,  10378872119606962691ULL,
    10378872119606962691ULL, 8090610036500830293ULL,  8090610036500830293ULL,
    4344607428252440236ULL,  16588278028574845570ULL, 9715972312635291310ULL,
    7533708245498279020ULL,  4635948021966758553ULL,  16588009470952147952ULL,
    4167718287558680401ULL,  4167718287558680401ULL,  4318509562670322243ULL,
    4318509562670322243ULL,  12396636580140305425ULL, 12396636580140305425ULL,
    11494866114901814141ULL, 11494866114901814141ULL, 15424902076311931126ULL,
    7387049353248287907ULL,  12749558130512873047ULL, 12749558130512873047ULL,
    15867285759649840656ULL, 208057952152174211ULL,   16120482370790226949ULL,
    16120482370790226949ULL, 11627563076209617143ULL, 11627563076209617143ULL,
    9037112493314001545ULL,  11107268542875171194ULL, 10671951223531389976ULL,
    12486228408862651538ULL, 8000965664931264140ULL,  2807739372585288073ULL,
    17168186632156604812ULL, 15734293433030312314ULL, 7832720027553174549ULL,
    7832720027553174549ULL,  14873478589898384862ULL, 14873478589898384862ULL,
    4126413939238069590ULL,  15526721306711390630ULL, 4692766498243963102ULL,
    6960835013825629973ULL,  3907847308643042584ULL,  3907847308643042584ULL,
    12336134155859072663ULL, 12336134155859072663ULL, 7210208537798928194ULL,
    7210208537798928194ULL,  10794459139629628605ULL, 10671714014086346450ULL,
    373055964164396248ULL,   4583359722412018142ULL,  11892220951146919026ULL,
    9234285899369957511ULL,  15788110768833770607ULL, 15770704412358341482ULL,
    10897346059587394183ULL, 11088012991953180977ULL, 14874288572958979610ULL,
    14874288572958979610ULL, 6593620576154736406ULL,  6593620576154736406ULL,
    12255904076118424763ULL, 9735720397813549821ULL,  17344510081481896302ULL,
    2349265858735788513ULL,  17934476810299642390ULL, 7429995948429700661ULL,
    6383959474186131195ULL,  6383959474186131195ULL,  11516384748322849150ULL,
    11516384748322849150ULL, 2713498191694685207ULL,  15962102530659180970ULL,
    4624829943721443207ULL,  10851691990800180120ULL, 5612451947669425312ULL,
    7100998932974550802ULL,  14079394246866929203ULL, 8406995077437023880ULL,
    5199588761152200619ULL,  5199588761152200619ULL,  1887292234657676901ULL,
    1887292234657676901ULL,  14744341634879454916ULL, 11607943491230946337ULL,
    5105592634673210156ULL,  969020169953754902ULL,   6783713302135956201ULL,
    16203394944284037879ULL, 17646699563827096949ULL, 17646699563827096949ULL,
    16619568705015958800ULL, 16619568705015958800ULL, 1144215186043427150ULL,
    1144215186043427150ULL,  17763893725076798586ULL, 17763893725076798586ULL,
    3823324250294455073ULL,  15787277261165906036ULL, 11144214449998136555ULL,
    1329094114536603607ULL,  5628650458869464580ULL,  17788778662916098139ULL,
    7520565096795332390ULL,  7520565096795332390ULL,  10872522519088757356ULL,
    10872522519088757356ULL, 17486493719312385194ULL, 13950851020644110578ULL,
    9288438376925343736ULL,  15292045264324890414ULL, 8016505054717816565ULL,
    16216026797849170698ULL, 14829701613816608158ULL, 10260012398267738407ULL,
    9909436395142670398ULL,  9909436395142670398ULL,  3916817313725756367ULL,
    3916817313725756367ULL,  8950702603733241998ULL,  16104687950035811883ULL,
    9441216759478343141ULL,  7806333380814743761ULL,  5903268192357025540ULL,
    12231418615376629397ULL, 8271640161248259506ULL,  9541266670192831145ULL,
    8828006510455623857ULL,  10634797851241405506ULL, 5419135386369075030ULL,
    5806122178423607643ULL,  2851507239825078617ULL,  17585519448982568945ULL,
    4160950042060525502ULL,  14010979882273806348ULL, 15168926199977646498ULL,
    2700580239610189197ULL,  1687333675604346358ULL,  9851136706440163899ULL,
    7992427471413142582ULL,  6525776968182188087ULL,  16096681793955882191ULL,
    10034022602691705919ULL, 3298868023626219884ULL,  7528351739041690720ULL,
    16411383396165456209ULL, 3020533059548514749ULL,  17747455696268837351ULL,
    246792260689382475ULL,   12658832698876824796ULL, 13567619635119183469ULL,
    17006988749345960949ULL, 17006988749345960949ULL, 15906613267493656600ULL,
    917866869790661141ULL,   16410545755326598945ULL, 12941161586208474454ULL,
    6512947180744402667ULL,  10661503898791716978ULL, 3026582690974810120ULL,
    17580787267044494082ULL, 886079640021435594ULL,   4469562124484600905ULL,
    1884404169223865085ULL,  1884404169223865085ULL,  17004652729244690389ULL,
    17004652729244690389ULL, 14392350277764145240ULL, 11809574200924031691ULL,
    1818270217235044682ULL,  2643938016930752848ULL,  8004636128690688753ULL,
    5698833787869484076ULL,  13469224505152344875ULL, 13469224505152344875ULL,
    15340874726858490188ULL, 15340874726858490188ULL, 12184069556976324367ULL,
    9581460711601052626ULL,  13595170751983962055ULL, 13595170751983962055ULL,
    18259509220207994183ULL, 860287263924701727ULL,   13330184468673482873ULL,
    13052871119682062479ULL, 1474347104084649335ULL,  14977346884624414042ULL,
    11043456026881657881ULL, 11043456026881657881ULL, 13962757405691860049ULL,
    9784904840697450677ULL,  16219156847838358758ULL, 17549532298355258021ULL,
    11758862071730206562ULL, 11589212575873502796ULL, 1179639390299625859ULL,
    1179639390299625859ULL,  2467180101169162055ULL,  11225931038368875345ULL,
    1238837903702741237ULL,  1238837903702741237ULL,  12676855885225439702ULL,
    15002613267584049396ULL, 12757109060821163427ULL, 12371888954381154986ULL,
    15606045387351716195ULL, 10922219926743993879ULL, 7471963975850160989ULL,
    4392198489861578440ULL,  15195915774039745031ULL, 17579615796476612139ULL,
    5445445711005863240ULL,  5445445711005863240ULL,  12108348507031677175ULL,
    2770587197942916671ULL,  17110007623227764988ULL, 6910743091823493914ULL,
    14763224546338376306ULL, 8456164892699773501ULL,  15349524261487227138ULL,
    17641120121350371617ULL, 13874238345963867060ULL, 7300798885370036075ULL,
    12740010927944248965ULL, 18289750254012213864ULL, 13924382619163353803ULL,
    12425002736796057772ULL, 14734976432879147394ULL, 18097340035598475844ULL,
    15409789616625602137ULL, 14325439527070672765ULL, 12895365260804678551ULL,
    14158165766381688382ULL, 12260275976745376645ULL, 3608214589640204015ULL,
    10055219653461144909ULL, 1894439826622078109ULL,  16052248409900191542ULL,
    6037859736364940158ULL,  13839961127909939169ULL, 4487839220975953976ULL,
    8369723514151952157ULL,  3777700387265540141ULL,  5652048981874931430ULL,
    10809809616107583910ULL, 6109534673153526250ULL,  6109534673153526250ULL,
    10859163002359050597ULL, 9714260113511189422ULL,  16642644264660723230ULL,
    1581113182983049163ULL,  18019060888317995352ULL, 2988721277836694447ULL,
    4639852306910401979ULL,  10401657314493671980ULL, 9054883504380768045ULL,
    9054883504380768045ULL,  3462736413302242735ULL,  3462736413302242735ULL,
    10948955177430033155ULL, 13903695288945168472ULL, 4263831929024114407ULL,
    4263831929024114407ULL,  7591684522184314582ULL,  9898922992646800897ULL,
    9267573037782984439ULL,  9665062684643209171ULL,  13706064121412464099ULL,
    9559743085615144679ULL,  11602158323408574522ULL, 11602158323408574522ULL,
    8942809253174302001ULL,  8942809253174302001ULL,  2825538771142162422ULL,
    963672026949628956ULL,   15977935630611605596ULL, 11413152096751008970ULL,
    15734449331722610549ULL, 5155350599655097698ULL,  17107719926749373311ULL,
    11280501769530303011ULL, 12890341908958201856ULL, 12890341908958201856ULL,
    13778749766083838735ULL, 13778749766083838735ULL, 3152493405516762905ULL,
    6621878086742284089ULL,  17184735217662073376ULL, 721106446913731618ULL,
    4918550298592974631ULL,  4918550298592974631ULL,  6078336664004592949ULL,
    4975883265556083452ULL,  9430386132263815580ULL,  9430386132263815580ULL,
    9486502418075523348ULL,  1157334016300464559ULL,  13141099642271279460ULL,
    13355541887961082089ULL, 712864507493588383ULL,   7269548768737816787ULL,
    17399703041335196523ULL, 17399703041335196523ULL, 14361650819232341138ULL,
    14346045874914317255ULL, 1613952196680424957ULL,  1613952196680424957ULL,
    8747496400966913094ULL,  8747496400966913094ULL,  9887260461585043766ULL,
    15957469689631919246ULL, 11851266410590544157ULL, 17105124550286306344ULL,
    16254815768921491197ULL, 13555221596642250488ULL, 11300821002978660901ULL,
    17465561988277995365ULL, 14087025435705678872ULL, 10630989118756825848ULL,
    19866271155517838ULL,    11964287373404119552ULL, 10396749298258528802ULL,
    6340477594624837353ULL,  815900600025601818ULL,   16919282008747682965ULL,
    9304674459061096172ULL,  17523210199919091307ULL, 7467817327676725119ULL,
    3908952732729338074ULL,  8561821419358000706ULL,  8561821419358000706ULL,
    8280628841210631501ULL,  8539620602264040695ULL,  1157977674843182231ULL,
    12891577682694735336ULL, 4511939959969103845ULL,  5639276324622093903ULL,
    14263330004593509258ULL, 14564388951226371565ULL, 7503011562945757648ULL,
    14651955070769743955ULL, 8289990678953753022ULL,  8289990678953753022ULL,
    13966941841537790255ULL, 14800743240960396098ULL, 2803413015225406758ULL,
    5756326628702877559ULL,  4047858594917740461ULL,  18019082506731239141ULL,
    12867140219266309704ULL, 12867140219266309704ULL, 17649464173944856405ULL,
    17649464173944856405ULL, 1648127740866701971ULL,  11064757908926256233ULL,
    18134503160599324316ULL, 4327935725859926024ULL,  12300958803700757157ULL,
    4677166521673577108ULL,  5338377036947491699ULL,  1160736135727847159ULL,
    17434884008209228251ULL, 14372458122486340803ULL, 8205396972801911765ULL,
    8205396972801911765ULL,  14868844391247244542ULL, 16015973245078648708ULL,
    8814463314855839554ULL,  1877813518163160401ULL,  9056785186272347073ULL,
    17558235601451833798ULL, 5862656693009830283ULL,  9622483615990338056ULL,
    790762325709748672ULL,   9233365219128199772ULL,  9662690924564415355ULL,
    9662690924564415355ULL,  2753277350409622465ULL,  4742157063586607784ULL,
    7324820342893221593ULL,  6348406366955881716ULL,  7140312172161388012ULL,
    15900672433280247627ULL, 9134733592886210396ULL,  6172506513145687226ULL,
    11956893391285132086ULL, 5110371942317305639ULL,  2532999803790761807ULL,
    2532999803790761807ULL,  5564858856736901170ULL,  1273008015084059809ULL,
    4019902380764329525ULL,  11664122520546857653ULL, 9773051991279769440ULL,
    6478353496461738325ULL,  7643685528021936535ULL,  16169407175307471531ULL,
    5791254069843079318ULL,  17620788041959587403ULL, 14473794322796063197ULL,
    14473794322796063197ULL, 1709121616249980962ULL,  109489010928388819ULL,
    17565502097714482945ULL, 9993564819239299655ULL,  3210325279965827975ULL,
    14084540458791908263ULL, 11192599677637359020ULL, 1319042818856658319ULL,
    14300769004672708284ULL, 13553652734732241884ULL, 3021624449475774142ULL,
    3021624449475774142ULL,  12898019734831949619ULL, 8130447249465363765ULL,
    14385354160981944003ULL, 13501890681553233070ULL, 15392400971307676427ULL,
    3737079876713090502ULL,  7937148240312829297ULL,  7937148240312829297ULL,
    18079002331252576439ULL, 17258492446181165706ULL, 12132237100587252885ULL,
    11151167516566406146ULL, 2463539436294415648ULL,  10985308747043999154ULL,
    9367180484506979865ULL,  15379125684562366240ULL, 9710419409601521773ULL,
    58399049280892518ULL,    12463133966124339032ULL, 9174801984548557229ULL,
    8835362232063098109ULL,  17327524503456157235ULL, 17932340711431279330ULL,
    17932340711431279330ULL, 9830249941217115055ULL,  13150121337520177124ULL,
    10084029481676314624ULL, 18145146601345400927ULL, 14035903624569537087ULL,
    11393561617668775256ULL, 6207132859772011348ULL,  6207132859772011348ULL,
    16059222195466267796ULL, 6934802097471945962ULL,  11106062980471715806ULL,
    11106062980471715806ULL, 14278474825994900351ULL, 3978753653348083825ULL,
    4268492828725801763ULL,  10848608586247588150ULL, 16576617004695233456ULL,
    9945572522848101393ULL,  6493057987768854458ULL,  6493057987768854458ULL,
    12963155786209594001ULL, 12963155786209594001ULL, 12749465841165153824ULL,
    3415581303759456407ULL,  5391294484761784512ULL,  11308127370936497584ULL,
    4361962844403376859ULL,  16133344446431264939ULL, 9680832565449983869ULL,
    5880684347960560136ULL,  14313188120490103315ULL, 17930553852320577829ULL,
    8648357099984795415ULL,  6587364309116703885ULL,  15136232232161201994ULL,
    13276320670022812733ULL, 7506449077585584859ULL,  10710742715531722958ULL,
    2803821975372336561ULL,  8460108578944344449ULL,  436031593808756430ULL,
    10383890839239137762ULL, 10138686832763664824ULL, 10138686832763664824ULL,
    18350898230534261481ULL, 18350898230534261481ULL, 8317531529371065814ULL,
    1892883733117466307ULL,  1083690094485349985ULL,  225725744454738792ULL,
    3751963108877796844ULL,  9122994003257520412ULL,  3064726983074653216ULL,
    9917149084345324814ULL,  15276637341489155309ULL, 15276637341489155309ULL,
    12779344087670187518ULL, 12779344087670187518ULL, 8459059671181278273ULL,
    8986676536463523408ULL,  17706721490779998019ULL, 16682379992889092516ULL,
    8672238321326632983ULL,  5543571787756821647ULL,  1974003666090726368ULL,
    11967915789844788443ULL, 1679698446260646616ULL,  1679698446260646616ULL,
    15362336178915874538ULL, 8095273797112529593ULL,  16652777657012016725ULL,
    12451717271062388445ULL, 11749366152281307250ULL, 14940094447732526989ULL,
    17414374420407889538ULL, 8302461478539560658ULL,  4198760191228685865ULL,
    17698984050455313183ULL, 13255884006996629665ULL, 12983835287732832994ULL,
    12515240719097534791ULL, 12515240719097534791ULL, 3726323276589544599ULL,
    5990998665200705579ULL,  9047094488430228632ULL,  13597031978293347537ULL,
    10411718843718814898ULL, 11278844028933879999ULL,
};

} // namespace

GLINTFX_TEST(triangulation_random_oracle) {
    // 200 scenes, both rules, the full oracle on each. A status other than ok can only be the
    // ceiling of the sweep, and it is counted here (it is not expected on this family).
    std::size_t refused = 0;
    std::size_t oracled = 0;
    std::array<std::uint64_t, 800> observed{};
    g_cover_samples = 512;
    for (std::uint64_t family = 0; family < 2; ++family) {
        for (std::uint64_t seed = 1; seed <= 200; ++seed) {
            std::uint64_t state = seed * 0x9e3779b97f4a7c15ULL + family;
            const scene s = family == 0 ? star_scene(state) : tangle_scene(state);
            for (gltfx_fill_rule rule : {gltfx_fill_rule::nonzero, gltfx_fill_rule::even_odd}) {
                const run_out r = run(s, rule);
                if (r.status != triangulation_status::ok) {
                    ++refused;
                    check(r.status == triangulation_status::too_many_crossings, "aleatorio_status");
                    observed[(family * 200 + (seed - 1)) * 2 +
                             (rule == gltfx_fill_rule::nonzero ? 0 : 1)] = 1;
                    continue;
                }
                ++oracled;
                oracle(s, rule, r, seed * 7919ULL + family, "aleatorio_oracle");
                const std::uint64_t digest = fnv_of(r);
                std::println("polygon_triangulation_test: ancora familia={} semente={} regra={} "
                             "triangulos={} fnv={}",
                             family, seed, static_cast<int>(rule), r.rep.triangles, digest);
                observed[(family * 200 + (seed - 1)) * 2 +
                         (rule == gltfx_fill_rule::nonzero ? 0 : 1)] = digest;
            }
        }
    }
    g_cover_samples = 4096;
    for (std::size_t slot = 0; slot < observed.size(); ++slot) {
        if (observed[slot] != k_random_anchor[slot]) {
            std::println(
                "polygon_triangulation_test: ancora_diverge slot={} observado={} tabela={}", slot,
                observed[slot], k_random_anchor[slot]);
        }
        check(observed[slot] == k_random_anchor[slot], "aleatorio_ancora");
    }
    std::println("polygon_triangulation_test: aleatorio cenas_oraculo={} recusadas={}", oracled,
                 refused);
    std::println("polygon_triangulation_test: casos={}", g_checks);
}
