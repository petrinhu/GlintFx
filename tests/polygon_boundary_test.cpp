// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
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
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/polygon_winding.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_boundary_test.cpp - R2D-FILL-POLYGON, P5b (D-WP1-0207 to D-WP1-0209). The boundary of the
// painted set. The ORACLE is independent of the sweep: for each input piece it takes two samples,
// one on each side, and counts their windings directly from the INPUT edges with Sunday's rule and
// exact_cross. It never calls winding_number (the sweep's query), and never reads the output of
// fill_boundary. A piece is expected in the output if and only if the rule decides its two sides
// differently; filled_on_left is the answer on the left side. Every check counts (GL-40), and a run
// with zero checks fails.
//
// RED, SEEN: the log of each sketch is in .trabalho/w9b/fill/logs-p5b/ (one file per sketch).

using glintfx::gltfx_fill_rule;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::boundary_input;
using glintfx::draw2d::boundary_report;
using glintfx::draw2d::boundary_status;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::crossing_status;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::fill_boundary;
using glintfx::draw2d::filled_by_rule;
using glintfx::draw2d::filled_edge;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::release_filled_edges;
using glintfx::draw2d::same_point;

namespace {

constexpr std::size_t k_none = static_cast<std::size_t>(-1);

int g_checks = 0;

void count_check(bool ok, std::string_view name) {
    ++g_checks;
    if (!ok) {
        std::println("polygon_boundary_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// A polygon call: its points and the exclusive end of each contour (as contour_ends).
struct scene {
    std::vector<gltfx_vec2_world> points;
    std::vector<std::uint32_t> ends;
};

// The sweep's view of a scene: the input edges as build_polygon_edges keeps them, and the pieces
// split_polygon_edges leaves. Both are copies, so the oracle never touches the sweep's buffers.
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
    out.edges.assign(edges.data, edges.data + edges.size);
    out.pieces.assign(pieces.data, pieces.data + pieces.size);
    alloc.release(edges.data);
    alloc.release(pieces.data);
    return ok;
}

struct run_result {
    boundary_status status = boundary_status::fault;
    std::vector<filled_edge> out;
    boundary_report report{};
};

run_result run_boundary(std::span<const polygon_piece> pieces, gltfx_fill_rule rule) {
    pod_buffer<filled_edge> out;
    boundary_report rep{};
    run_result r;
    r.status = fill_boundary(default_batch_allocator(), boundary_input{pieces, rule}, out, rep);
    r.report = rep;
    r.out.assign(out.data, out.data + out.size);
    if (out.data != nullptr) {
        release_filled_edges(default_batch_allocator(), out);
    }
    return r;
}

// ---- oracle, from the input edges only ------------------------------------------------------

// Sunday's rule over the input edges: one edge's crossing of the ray to the right of `p`.
int edge_sunday(const polygon_edge &e, gltfx_vec2_world p) {
    if (e.from.y <= p.y) {
        if (e.to.y > p.y && glintfx::draw2d::exact_cross(e.from, e.to, e.from, p).sign > 0) {
            return 1;
        }
        return 0;
    }
    if (e.to.y <= p.y && glintfx::draw2d::exact_cross(e.from, e.to, e.from, p).sign < 0) {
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

// The sign of an exact cross product, as an int for the products below.
int sgn(int s) { return s; }

// True when the segment mid -> s crosses no input edge properly (touching at an end is allowed).
// The edges through the midpoint itself (the piece's own supporting edges, which an output of the
// rounded crossings can leave a hair off) are not separators: they are the piece.
double dist_to_segment(gltfx_vec2_world p, const polygon_edge &e);

// One float ulp at the magnitude of p: 2^-23 * max(1, |p.x|, |p.y|) (Emenda 12, b).
double tol_at(gltfx_vec2_world p) {
    return std::ldexp(1.0, -23) * std::max({1.0, std::fabs(p.x), std::fabs(p.y)});
}

bool sustains(const polygon_piece &piece, const polygon_edge &e) {
    return dist_to_segment(piece.left, e) <= tol_at(piece.left) &&
           dist_to_segment(piece.right, e) <= tol_at(piece.right);
}

bool separated(const std::vector<polygon_edge> &edges, const polygon_piece &piece,
               gltfx_vec2_world mid, gltfx_vec2_world s) {
    for (const polygon_edge &e : edges) {
        // An edge that sustains the piece (both ends within one float ulp of it) is the piece, not
        // a separator (Emenda 12, b).
        if (sustains(piece, e)) {
            continue;
        }
        const int o1 = sgn(glintfx::draw2d::exact_cross(mid, s, mid, e.from).sign);
        const int o2 = sgn(glintfx::draw2d::exact_cross(mid, s, mid, e.to).sign);
        const int o3 = sgn(glintfx::draw2d::exact_cross(e.from, e.to, e.from, mid).sign);
        const int o4 = sgn(glintfx::draw2d::exact_cross(e.from, e.to, e.from, s).sign);
        if (o1 * o2 < 0 && o3 * o4 < 0) {
            return false;
        }
    }
    return true;
}

double dist_to_segment(gltfx_vec2_world p, const polygon_edge &e) {
    const double dx = e.to.x - e.from.x;
    const double dy = e.to.y - e.from.y;
    const double len2 = dx * dx + dy * dy;
    double t = 0.0;
    if (len2 > 0.0) {
        t = ((p.x - e.from.x) * dx + (p.y - e.from.y) * dy) / len2;
        t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    }
    const double qx = e.from.x + t * dx - p.x;
    const double qy = e.from.y + t * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

// The sample is at least 1e-6 from every input edge; a closer one is not trusted.
bool far_from_edges(const std::vector<polygon_edge> &edges, gltfx_vec2_world p) {
    for (const polygon_edge &e : edges) {
        if (dist_to_segment(p, e) < 1e-6) {
            return false;
        }
    }
    return true;
}

gltfx_vec2_world offset_sample(gltfx_vec2_world mid, gltfx_vec2_world left, gltfx_vec2_world right,
                               double delta, double side) {
    const double dx = right.x - left.x;
    const double dy = right.y - left.y;
    const double len = std::sqrt(dx * dx + dy * dy);
    // The left of the direction left -> right is (-dy, dx).
    return gltfx_vec2_world{mid.x + side * delta * (-dy) / len, mid.y + side * delta * dx / len};
}

struct oracle_row {
    bool skipped = true;
    bool include = false;
    bool filled_left = false;
};

// Halves delta from 2^-6 down to 2^-12 until no input edge separates the midpoint from either
// sample. Failing that, or a sample within 1e-6 of an edge, the piece is counted as skipped.
oracle_row oracle_of(const std::vector<polygon_edge> &edges, const polygon_piece &piece,
                     gltfx_fill_rule rule) {
    oracle_row row;
    const gltfx_vec2_world mid{(piece.left.x + piece.right.x) / 2,
                               (piece.left.y + piece.right.y) / 2};
    const double length = std::hypot(piece.right.x - piece.left.x, piece.right.y - piece.left.y);
    if (length < 64 * tol_at(mid)) {
        return row; // too short to sample without the edges of its own
    }
    for (int k = 6; k <= 12; ++k) {
        const double delta = std::ldexp(1.0, -k);
        const gltfx_vec2_world sl = offset_sample(mid, piece.left, piece.right, delta, 1.0);
        const gltfx_vec2_world sr = offset_sample(mid, piece.left, piece.right, delta, -1.0);
        if (!separated(edges, piece, mid, sl) || !separated(edges, piece, mid, sr)) {
            continue;
        }
        if (!far_from_edges(edges, sl) || !far_from_edges(edges, sr)) {
            return row;
        }
        const bool fl = filled_by_rule(sunday(edges, sl), rule);
        const bool fr = filled_by_rule(sunday(edges, sr), rule);
        row.skipped = false;
        row.include = fl != fr;
        row.filled_left = fl;
        return row;
    }
    return row;
}

std::size_t g_checked_total = 0;
std::size_t g_skipped_total = 0;

std::size_t find_piece(std::span<const polygon_piece> pieces, const filled_edge &e) {
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        if (same_point(pieces[i].left, e.left) && same_point(pieces[i].right, e.right)) {
            return i;
        }
    }
    return k_none;
}

// Checks one run against the oracle: status, order, presence and side of every piece, and a
// non-empty sample (zero checked reproves, GL-40). Returns the number of pieces checked.
std::size_t verify(const built &b, gltfx_fill_rule rule, const run_result &r,
                   std::string_view name) {
    const std::span<const polygon_piece> pieces{b.pieces};
    count_check(r.status == boundary_status::ok, name);
    std::vector<oracle_row> rows;
    std::size_t skipped = 0;
    for (const polygon_piece &p : pieces) {
        rows.push_back(oracle_of(b.edges, p, rule));
        skipped += rows.back().skipped ? 1 : 0;
    }
    std::vector<std::size_t> hit(pieces.size(), k_none);
    bool ordered = true;
    std::size_t last = k_none;
    for (std::size_t o = 0; o < r.out.size(); ++o) {
        const std::size_t j = find_piece(pieces, r.out[o]);
        if (j == k_none) {
            count_check(false, name);
            continue;
        }
        ordered = ordered && (last == k_none || j > last);
        last = j;
        hit[j] = o;
    }
    count_check(ordered, name);
    std::size_t checked = 0;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        if (rows[i].skipped) {
            continue;
        }
        ++checked;
        const bool present = hit[i] != k_none;
        if (present != rows[i].include) {
            std::println(
                "polygon_boundary_test: DIAG piece ({},{})-({},{}) w={} present={} expected={}",
                pieces[i].left.x, pieces[i].left.y, pieces[i].right.x, pieces[i].right.y,
                pieces[i].weight, present, rows[i].include);
        }
        count_check(present == rows[i].include, name);
        if (present) {
            if (r.out[hit[i]].filled_on_left != rows[i].filled_left) {
                std::println(
                    "polygon_boundary_test: DIAG side piece ({},{})-({},{}) got={} expected={}",
                    pieces[i].left.x, pieces[i].left.y, pieces[i].right.x, pieces[i].right.y,
                    r.out[hit[i]].filled_on_left, rows[i].filled_left);
            }
            count_check(r.out[hit[i]].filled_on_left == rows[i].filled_left, name);
        }
    }
    std::println("polygon_boundary_test: {} conferidas={} puladas={} saida={}", name, checked,
                 skipped, r.out.size());
    g_checked_total += checked;
    g_skipped_total += skipped;
    return checked;
}

// Both rules over one scene, with the expected output sizes when the case states them.
void check_scene(std::string_view name, const scene &s, std::optional<std::size_t> nonzero,
                 std::optional<std::size_t> even_odd) {
    built b;
    count_check(build_scene(s, b), name);
    const gltfx_fill_rule rules[] = {gltfx_fill_rule::nonzero, gltfx_fill_rule::even_odd};
    for (gltfx_fill_rule rule : rules) {
        const run_result r = run_boundary(b.pieces, rule);
        // Zero checked on a non-empty scene reproves (GL-40).
        count_check(verify(b, rule, r, name) > 0 || b.pieces.empty(), name);
        const std::optional<std::size_t> want =
            rule == gltfx_fill_rule::nonzero ? nonzero : even_odd;
        if (want) {
            count_check(r.out.size() == *want, name);
        }
    }
}

// The flag the output gives to the piece with these ends (k_none-free: the case expects it).
std::optional<bool> flag_of(const run_result &r, gltfx_vec2_world l, gltfx_vec2_world rt) {
    for (const filled_edge &e : r.out) {
        if (same_point(e.left, l) && same_point(e.right, rt)) {
            return e.filled_on_left;
        }
    }
    return std::nullopt;
}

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

scene square(double x0, double y0, double x1, double y1, bool ccw) {
    scene s;
    if (ccw) {
        s.points = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
    } else {
        s.points = {{x0, y0}, {x0, y1}, {x1, y1}, {x1, y0}};
    }
    s.ends = {4};
    return s;
}

// Appends one contour of `pts` to `s`.
void add_contour(scene &s, std::initializer_list<gltfx_vec2_world> pts) {
    for (gltfx_vec2_world p : pts) {
        s.points.push_back(p);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
}

} // namespace

// Armed allocator: counts the live blocks (reservations minus releases) and refuses the call
// number `g_fail_at`. Blocks come only from the boundary call, so the count is its own.
namespace {
std::size_t g_calls = 0;
std::size_t g_fail_at = k_none;
long g_live = 0;

void *counted_reallocate(void *block, std::size_t bytes) noexcept {
    if (g_calls++ == g_fail_at) {
        return nullptr;
    }
    void *p = default_batch_allocator().reallocate(block, bytes);
    if (p != nullptr && block == nullptr) {
        ++g_live;
    }
    return p;
}

void counted_release(void *block) noexcept {
    if (block != nullptr) {
        --g_live;
        default_batch_allocator().release(block);
    }
}
} // namespace

// 1. The square drawn counter-clockwise and clockwise: the same four pieces, with the painted side
// on the left of the direction for the bottom and the right, and not for the left and the top.
GLINTFX_TEST(boundary_ccw_and_cw_square) {
    check_scene("ccw_square", square(0, 0, 4, 4, true), 4, 4);
    check_scene("cw_square", square(0, 0, 4, 4, false), 4, 4);

    built b;
    count_check(build_scene(square(0, 0, 4, 4, true), b), "ccw_build");
    const run_result r = run_boundary(b.pieces, gltfx_fill_rule::nonzero);
    count_check(flag_of(r, {0, 0}, {4, 0}) == std::optional<bool>{true}, "ccw_bottom_filled_left");
    count_check(flag_of(r, {4, 0}, {4, 4}) == std::optional<bool>{true}, "ccw_right_filled_left");
    count_check(flag_of(r, {0, 4}, {4, 4}) == std::optional<bool>{false}, "ccw_top_filled_right");
    count_check(flag_of(r, {0, 0}, {0, 4}) == std::optional<bool>{false}, "ccw_left_filled_right");
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 2. A square drawn twice over itself: winding 2 inside. nonzero keeps the four sides; even_odd
// paints nothing.
GLINTFX_TEST(boundary_repeated_square) {
    scene s;
    add_contour(s, {{0, 0}, {4, 0}, {4, 4}, {0, 4}});
    add_contour(s, {{0, 0}, {4, 0}, {4, 4}, {0, 4}});
    check_scene("repeated_square", s, 4, 0);
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 3. A square inside another, both counter-clockwise: nonzero keeps the outer four; even_odd keeps
// the eight, with the inner square painted on its outer side.
GLINTFX_TEST(boundary_nested_same_direction) {
    scene s;
    add_contour(s, {{0, 0}, {8, 0}, {8, 8}, {0, 8}});
    add_contour(s, {{2, 2}, {6, 2}, {6, 6}, {2, 6}});
    check_scene("nested_same", s, 4, 8);
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 4. A hole turned the other way: all eight pieces under both rules, the hole painted outside.
GLINTFX_TEST(boundary_hole_opposite_direction) {
    scene s;
    add_contour(s, {{0, 0}, {6, 0}, {6, 6}, {0, 6}});
    add_contour(s, {{2, 2}, {2, 4}, {4, 4}, {4, 2}});
    check_scene("hole_opposite", s, 8, 8);
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 5. The five-point star: the sweep must give 15 pieces first. nonzero paints the 10 outer pieces;
// even_odd paints all 15.
GLINTFX_TEST(boundary_star_five_points) {
    scene s;
    add_contour(s, {{0, 10}, {6, -8}, {-9, 3}, {9, 3}, {-6, -8}});
    built b;
    count_check(build_scene(s, b), "star_build");
    count_check(b.pieces.size() == 15, "star_pieces_15");
    check_scene("star_five", s, 10, 15);
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 6. The bowtie: six pieces; the two triangles have winding +1 and -1, both filled under both
// rules.
GLINTFX_TEST(boundary_bowtie) {
    scene s;
    add_contour(s, {{0, 0}, {2, 2}, {2, 0}, {0, 2}});
    check_scene("bowtie", s, 6, 6);
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 7. Two holes that touch at a point, and a hole that touches the outline at a point.
GLINTFX_TEST(boundary_pinch_holes) {
    scene s;
    add_contour(s, {{0, 0}, {12, 0}, {12, 12}, {0, 12}});
    add_contour(s, {{2, 2}, {2, 4}, {4, 4}, {4, 2}});
    add_contour(s, {{4, 4}, {4, 6}, {6, 6}, {6, 4}});
    add_contour(s, {{12, 6}, {10, 4}, {10, 8}});
    check_scene("pinch_holes", s, std::nullopt, std::nullopt);
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 8. No pieces in, no pieces out, status ok.
GLINTFX_TEST(boundary_empty_input) {
    const run_result r = run_boundary(std::span<const polygon_piece>{}, gltfx_fill_rule::nonzero);
    count_check(r.status == boundary_status::ok, "empty_status_ok");
    count_check(r.out.empty(), "empty_output_empty");
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 9. Random scenes with fixed seeds, both rules, checked against the independent oracle.
GLINTFX_TEST(boundary_random_oracle) {
    std::uint32_t seed = 12345;
    std::size_t total = 0;
    for (int set = 0; set < 40; ++set) {
        const scene s = random_scene(seed);
        built b;
        count_check(build_scene(s, b), "random_build");
        for (gltfx_fill_rule rule : {gltfx_fill_rule::nonzero, gltfx_fill_rule::even_odd}) {
            total += verify(b, rule, run_boundary(b.pieces, rule), "random_oracle");
        }
    }
    count_check(total > 0, "random_oracle_nonzero_sample");
    std::println("polygon_boundary_test: aleatorios conferidas={} puladas={}", g_checked_total,
                 g_skipped_total);
    count_check(g_skipped_total * 10 <= g_checked_total,
                "random_oracle_skipped_at_most_10_percent");
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 10. The output is in strictly increasing piece_before order, on every shape above.
GLINTFX_TEST(boundary_sorted_output) {
    scene star;
    add_contour(star, {{0, 10}, {6, -8}, {-9, 3}, {9, 3}, {-6, -8}});
    built b;
    count_check(build_scene(star, b), "sorted_build");
    const run_result r = run_boundary(b.pieces, gltfx_fill_rule::even_odd);
    verify(b, gltfx_fill_rule::even_odd, r, "sorted_star");
    for (std::size_t i = 1; i < r.out.size(); ++i) {
        const polygon_piece a{r.out[i - 1].left, r.out[i - 1].right, 0};
        const polygon_piece c{r.out[i].left, r.out[i].right, 0};
        count_check(glintfx::draw2d::piece_before(a, c), "sorted_strict");
    }
    std::println("polygon_boundary_test: casos={}", g_checks);
}

namespace {

std::uint64_t ceil_log2_of(std::uint64_t s) {
    std::uint64_t lg = 0;
    while ((std::uint64_t{1} << lg) < s) {
        ++lg;
    }
    return lg;
}

// The cost families of polygon_crossings_test, copied: the convex chain, the comb, the rings
// (the spiral's), and the thin bands.
std::vector<polygon_edge> convex_chain(std::int64_t n) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(n));
    for (std::int64_t i = 0; i < n; ++i) {
        list.push_back(
            polygon_edge{{double(i), double(i * i)}, {double(i + 1), double((i + 1) * (i + 1))}});
    }
    return list;
}

std::vector<polygon_edge> comb_teeth(std::int64_t n) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(n));
    for (std::int64_t i = 0; i < n; ++i) {
        list.push_back(polygon_edge{{double(2 * i), 0.0}, {double(2 * i), 10.0}});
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

// The floors of every parcel, derived from the input pieces (Emenda 12, a). Each is counted here,
// in a separate pass, from the pieces alone: the tree visits at least 2m (each piece enters and
// leaves once); the descents charged are at least the vertices that open a piece; the events give
// queue comparisons; the starts sharing a point need k - 1 comparisons each; and an insertion into
// a tree that holds a non-vertical piece calls a counted predicate.
struct parcel_floors {
    std::uint64_t tree = 0;
    std::uint64_t charge = 0;
    std::uint64_t queue = 0;
    std::uint64_t sorts = 0;
    std::uint64_t predicates = 0;
};

struct sweep_event_mark {
    gltfx_vec2_world at;
    bool is_start;
    std::size_t id;
};

parcel_floors derive_floors(const pod_buffer<polygon_piece> &pieces) {
    const std::size_t m = pieces.size;
    parcel_floors f;
    f.queue = m > 0 ? 2 * m - 1 : 0;
    std::size_t group = 0;
    for (std::size_t i = 0; i < m; ++i) {
        const bool opens = i == 0 || !same_point(pieces.data[i - 1].left, pieces.data[i].left);
        if (opens) {
            f.charge += 1;
            f.sorts += group > 0 ? group - 1 : 0;
            group = 0;
        }
        ++group;
    }
    f.sorts += group > 0 ? group - 1 : 0;
    std::vector<sweep_event_mark> marks;
    for (std::size_t i = 0; i < m; ++i) {
        marks.push_back({pieces.data[i].left, true, i});
        marks.push_back({pieces.data[i].right, false, i});
    }
    std::sort(marks.begin(), marks.end(), [](const sweep_event_mark &a, const sweep_event_mark &b) {
        if (!same_point(a.at, b.at)) {
            return glintfx::draw2d::point_before(a.at, b.at);
        }
        if (a.is_start != b.is_start) {
            return !a.is_start; // finishes before starts at one point
        }
        return a.id < b.id;
    });
    // Every erase finds its node, so it visits at least one. An insert visits at least one node
    // only when the tree already holds a piece: an insert into the empty tree descends to nothing.
    std::size_t active = 0;
    std::size_t active_nonvertical = 0;
    f.tree = m;
    for (const sweep_event_mark &e : marks) {
        const bool nonvertical = pieces.data[e.id].left.x != pieces.data[e.id].right.x;
        if (e.is_start) {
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

// Checks the measured parcels against the floors of the scene. A family in `must_move` (the bands)
// reproves if any floor is zero (GL-40): that is the proof that every floor bites somewhere.
void check_parcel_floors(const pod_buffer<polygon_piece> &pieces, const boundary_report &rep,
                         std::string_view name, bool must_move) {
    const parcel_floors f = derive_floors(pieces);
    std::println("polygon_boundary_test: parcelas {} fila={}/{} arvore={}/{} descida={}/{} "
                 "predicados={}/{} ordenacao={}/{}",
                 name, rep.queue_comparisons, f.queue, rep.tree_visits, f.tree,
                 rep.find_below_charge, f.charge, rep.predicate_calls, f.predicates, rep.sort_steps,
                 f.sorts);
    if (must_move) {
        count_check(f.predicates > 0 && f.sorts > 0 && f.queue > 0, name);
    }
    count_check(rep.tree_visits >= f.tree, name);
    count_check(rep.find_below_charge >= f.charge, name);
    count_check(rep.queue_comparisons >= f.queue, name);
    count_check(rep.predicate_calls >= f.predicates, name);
    count_check(rep.sort_steps >= f.sorts, name);
}

// Sweeps a family given as edges, then checks the boundary's cost against 32 m ceil(log2(m+2)).
void check_cost(std::string_view name, const std::vector<polygon_edge> &list) {
    const batch_allocator alloc = default_batch_allocator();
    pod_buffer<polygon_edge> edges;
    for (const polygon_edge &e : list) {
        if (!glintfx::draw2d::ensure_room(alloc, edges, 1)) {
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
    const std::uint64_t m = pieces.size;
    const std::uint64_t limit = 32 * m * ceil_log2_of(m + 2);
    const run_result r = run_boundary(std::span<const polygon_piece>{pieces.data, pieces.size},
                                      gltfx_fill_rule::nonzero);
    std::println("polygon_boundary_test: custo {} m={} custo={} limite={} saida={}", name, m,
                 r.report.cost, limit, r.out.size());
    count_check(r.status == boundary_status::ok, name);
    count_check(r.report.cost > 0 && r.report.cost <= limit, name);
    // The total is the sum of its parcels: a parcel that stops counting lowers the total too.
    const std::uint64_t parcels = r.report.queue_comparisons + r.report.tree_visits +
                                  r.report.find_below_charge + r.report.predicate_calls +
                                  r.report.sort_steps;
    count_check(r.report.cost == parcels, name);
    check_parcel_floors(pieces, r.report, name, std::string_view{name} == "faixas_2^13");
    alloc.release(edges.data);
    alloc.release(pieces.data);
}

} // namespace

// Hand-made (Emenda 11, item b): an input edge passes 5e-7 from the midpoint of the bottom piece
// without sustaining it, and crosses the upward sample. Only the edges that sustain the piece (both
// of its ends on them) are not separators, so this edge separates the midpoint from the sample and
// the piece is skipped. Excluding by the midpoint alone would sample across that edge.
GLINTFX_TEST(boundary_near_miss_edge_is_a_separator) {
    scene s;
    add_contour(s, {{0, 0}, {2, 0}, {1, 1}});
    // A horizontal edge 5e-7 above the midpoint (1,0), with both ends far from the piece's ends and
    // inside the triangle above: the midpoint-only rule drops it, the sustain rule keeps it.
    add_contour(s, {{0.5, 5e-7}, {1.5, 5e-7}, {1.0, 1e-3}});
    built b;
    count_check(build_scene(s, b), "near_miss_build");
    const polygon_piece *bottom = nullptr;
    for (const polygon_piece &p : b.pieces) {
        if (same_point(p.left, {0, 0}) && same_point(p.right, {2, 0})) {
            bottom = &p;
        }
    }
    count_check(bottom != nullptr, "near_miss_bottom_piece_present");
    if (bottom != nullptr) {
        const gltfx_vec2_world mid{1.0, 0.0};
        bool near = false;
        for (const polygon_edge &e : b.edges) {
            const double d = dist_to_segment(mid, e);
            if (d > 0 && d < 1e-6 && !sustains(*bottom, e)) {
                near = true;
            }
        }
        count_check(near, "near_miss_edge_precondition");
        count_check(oracle_of(b.edges, *bottom, gltfx_fill_rule::nonzero).skipped,
                    "near_miss_piece_skipped");
    }
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 11. The cost stays within 32 m ceil(log2(m + 2)) on the four families (I-1 of the cost decision).
// A zero cost on a non-empty input is a counter that did not count, and it fails here too.
// One case per family: a failing check throws out of its case, so a family that fails must not hide
// the others (Emenda 12, sabotage evidence).
GLINTFX_TEST(boundary_cost_convex) {
    check_cost("convexo_2^16", convex_chain(65536));
    std::println("polygon_boundary_test: casos={}", g_checks);
}

GLINTFX_TEST(boundary_cost_comb) {
    check_cost("pente_2^14", comb_teeth(16384));
    std::println("polygon_boundary_test: casos={}", g_checks);
}

GLINTFX_TEST(boundary_cost_rings) {
    check_cost("espiral_aneis_2^12", rings(4096));
    std::println("polygon_boundary_test: casos={}", g_checks);
}

GLINTFX_TEST(boundary_cost_bands) {
    check_cost("faixas_2^13", bands(8192));
    std::println("polygon_boundary_test: casos={}", g_checks);
}

// 12. Each allocation point is refused in turn: the call answers out_of_memory, leaves its output
// empty, and gives back every block it took (reservations equal releases).
GLINTFX_TEST(boundary_out_of_memory) {
    scene s;
    add_contour(s, {{0, 10}, {6, -8}, {-9, 3}, {9, 3}, {-6, -8}});
    built b;
    count_check(build_scene(s, b), "oom_build");
    const batch_allocator counted{counted_reallocate, counted_release};
    std::size_t armed = 0;
    for (std::size_t k = 0; k < 100000; ++k) {
        g_calls = 0;
        g_fail_at = k;
        g_live = 0;
        pod_buffer<filled_edge> out;
        boundary_report rep{};
        const boundary_status st = fill_boundary(
            counted,
            boundary_input{std::span<const polygon_piece>{b.pieces}, gltfx_fill_rule::nonzero}, out,
            rep);
        if (st == boundary_status::ok) {
            release_filled_edges(counted, out);
            count_check(g_live == 0, "oom_ok_balanced");
            break;
        }
        ++armed;
        count_check(st == boundary_status::out_of_memory, "oom_status");
        count_check(out.data == nullptr && out.size == 0, "oom_output_empty");
        count_check(g_live == 0, "oom_balanced");
    }
    count_check(armed > 0, "oom_armed_points");
    std::println("polygon_boundary_test: pontos_armados={}", armed);
    g_fail_at = k_none;
    std::println("polygon_boundary_test: casos={}", g_checks);
}
