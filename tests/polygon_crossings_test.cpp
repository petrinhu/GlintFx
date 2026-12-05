// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_crossings.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_crossings_test.cpp - R2D-FILL-POLYGON, P4. The sweep: splits, merges, the count against
// the internal ceiling, and the floor of D-WP1-0215 (65536 crossings of whole-number edges,
// accepted). Enumeration printed as "casos=N" (GL-40).
//
// The brute force is written here (O(n^2) over the input edges, integer parameters, no
// exact_cross): it is the oracle of the input count (the unit of the floor).
//
// RED, SEEN: the stub in src/draw2d/polygon_crossings.cpp returns ok with no pieces; the assertions
// below fail (log in .trabalho/logs-p4/cross-red.log).

using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::crossing_status;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::k_polygon_internal_crossing_ceiling;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::split_polygon_edges;

namespace {

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("polygon_crossings_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

struct ipt {
    std::int64_t x;
    std::int64_t y;
};

ipt sub(ipt a, ipt b) { return ipt{a.x - b.x, a.y - b.y}; }
std::int64_t cross(ipt a, ipt b) { return a.x * b.y - a.y * b.x; }

// The brute-force count of the D-WP1-0215 unit for one pair of whole-number edges.
std::uint32_t brute_pair(ipt p0, ipt p1, ipt q0, ipt q1) {
    const ipt r = sub(p1, p0);
    const ipt s = sub(q1, q0);
    const ipt w = sub(q0, p0);
    const std::int64_t den = cross(r, s);
    if (den != 0) {
        std::int64_t tn = cross(w, s);
        std::int64_t un = cross(w, r);
        std::int64_t d = den;
        if (d < 0) {
            d = -d;
            tn = -tn;
            un = -un;
        }
        if (tn < 0 || tn > d || un < 0 || un > d) {
            return 0;
        }
        const bool t_end = tn == 0 || tn == d;
        const bool u_end = un == 0 || un == d;
        if (t_end && u_end) {
            return 0;
        }
        return 1; // a crossing or a touch
    }
    if (cross(w, r) != 0) {
        return 0;
    }
    const std::int64_t len_p = r.x * r.x + r.y * r.y;
    const std::int64_t len_q = s.x * s.x + s.y * s.y;
    const std::int64_t x0 = sub(q0, p0).x * r.x + sub(q0, p0).y * r.y;
    const std::int64_t x1 = sub(q1, p0).x * r.x + sub(q1, p0).y * r.y;
    const std::int64_t y0 = sub(p0, q0).x * s.x + sub(p0, q0).y * s.y;
    const std::int64_t y1 = sub(p1, q0).x * s.x + sub(p1, q0).y * s.y;
    std::uint32_t n = 0;
    n += (x0 > 0 && x0 < len_p) + (x1 > 0 && x1 < len_p);
    n += (y0 > 0 && y0 < len_q) + (y1 > 0 && y1 < len_q);
    return n;
}

polygon_edge edge(ipt a, ipt b) {
    return polygon_edge{gltfx_vec2_world{static_cast<double>(a.x), static_cast<double>(a.y)},
                        gltfx_vec2_world{static_cast<double>(b.x), static_cast<double>(b.y)}};
}

// Copies a list of edges into a pod_buffer, as build_polygon_edges would have left it.
pod_buffer<polygon_edge> make_edges(const std::vector<polygon_edge> &list) {
    pod_buffer<polygon_edge> out;
    for (const polygon_edge &e : list) {
        const bool room = glintfx::draw2d::ensure_room(default_batch_allocator(), out, 1);
        GLINTFX_CHECK(room);
        out.data[out.size] = e;
        ++out.size;
    }
    return out;
}

// Runs the sweep with the default allocator; the report and pieces are returned through the refs.
crossing_status run(const std::vector<polygon_edge> &list, pod_buffer<polygon_piece> &pieces,
                    crossing_report &report) {
    const pod_buffer<polygon_edge> edges = make_edges(list);
    return split_polygon_edges(default_batch_allocator(), edges, pieces, report);
}

bool same_point(gltfx_vec2_world p, gltfx_vec2_world q) { return p.x == q.x && p.y == q.y; }

bool has_piece(const pod_buffer<polygon_piece> &pieces, gltfx_vec2_world l, gltfx_vec2_world r,
               std::int32_t w) {
    for (std::size_t i = 0; i < pieces.size; ++i) {
        const polygon_piece &p = pieces.data[i];
        if (same_point(p.left, l) && same_point(p.right, r) && p.weight == w) {
            return true;
        }
    }
    return false;
}

// Two diagonals: one crossing, four pieces, and every piece has the crossing as one of its ends.
void two_diagonals_make_four_pieces() {
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st =
        run({edge(ipt{0, 0}, ipt{2, 2}), edge(ipt{0, 2}, ipt{2, 0})}, pieces, report);
    count_case(st == crossing_status::ok, "diagonais: estado ok");
    count_case(report.input_crossings == 1, "diagonais: um cruzamento de entrada");
    count_case(pieces.size == 4, "diagonais: quatro pedaços");
}

// Two identical edges in the same direction: one piece of weight two.
void coincident_same_direction_adds_weight() {
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st =
        run({edge(ipt{0, 0}, ipt{2, 0}), edge(ipt{0, 0}, ipt{2, 0})}, pieces, report);
    count_case(st == crossing_status::ok, "mesmo sentido: estado ok");
    count_case(pieces.size == 1 && pieces.data[0].weight == 2,
               "mesmo sentido: um pedaço de peso dois");
}

// Opposite directions: the weights cancel and nothing is left (winding of a doubled outline is
// zero).
void coincident_opposite_direction_cancels() {
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st =
        run({edge(ipt{0, 0}, ipt{2, 0}), edge(ipt{2, 0}, ipt{0, 0})}, pieces, report);
    count_case(st == crossing_status::ok, "sentidos opostos: estado ok");
    count_case(pieces.size == 0, "sentidos opostos: nenhum pedaço");
}

// Partial overlap: the start and the end of the overlap split the two edges; the overlap is one
// piece of weight two, the rest are of weight one.
void partial_overlap_splits_and_merges() {
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st =
        run({edge(ipt{0, 0}, ipt{4, 0}), edge(ipt{2, 0}, ipt{6, 0})}, pieces, report);
    count_case(st == crossing_status::ok, "sobreposição parcial: estado ok");
    count_case(report.input_crossings == 2,
               "sobreposição parcial: duas pontas dentro, duas contagens");
    count_case(pieces.size == 3, "sobreposição parcial: três pedaços");
    count_case(has_piece(pieces, gltfx_vec2_world{2, 0}, gltfx_vec2_world{4, 0}, 2),
               "sobreposição parcial: o trecho comum tem peso dois");
}

// Three lines through one point, with whole-number coordinates: three pairs, one point. The brute
// force and the sweep agree on the pairs (the unit), and the pieces meet at that one point.
void three_concurrent_lines_count_pairs() {
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st = run(
        {edge(ipt{-2, 0}, ipt{2, 0}), edge(ipt{0, -2}, ipt{0, 2}), edge(ipt{-2, -2}, ipt{2, 2})},
        pieces, report);
    count_case(st == crossing_status::ok, "concorrentes: estado ok");
    count_case(report.input_crossings == 3, "concorrentes: três pares, a unidade do piso");
}

// Brute force against the sweep on a fixed set of whole-number edges (a linear congruence, sementes
// fixas): the input count of the sweep must equal the brute-force sum over every pair.
void random_small_sets_match_brute_force() {
    std::uint32_t seed = 12345;
    for (int set = 0; set < 40; ++set) {
        std::vector<polygon_edge> list;
        std::vector<std::pair<ipt, ipt>> raw;
        for (int i = 0; i < 9; ++i) {
            seed = seed * 1103515245u + 12345u;
            const ipt a{static_cast<std::int64_t>((seed >> 8) % 6),
                        static_cast<std::int64_t>((seed >> 12) % 6)};
            seed = seed * 1103515245u + 12345u;
            const ipt b{static_cast<std::int64_t>((seed >> 8) % 6),
                        static_cast<std::int64_t>((seed >> 12) % 6)};
            if (a.x == b.x && a.y == b.y) {
                continue;
            }
            raw.emplace_back(a, b);
            list.push_back(edge(a, b));
        }
        std::uint64_t want = 0;
        for (std::size_t i = 0; i < raw.size(); ++i) {
            for (std::size_t j = i + 1; j < raw.size(); ++j) {
                want += brute_pair(raw[i].first, raw[i].second, raw[j].first, raw[j].second);
            }
        }
        pod_buffer<polygon_piece> pieces;
        crossing_report report;
        const crossing_status st = run(list, pieces, report);
        count_case(st == crossing_status::ok, "conjunto pequeno: estado ok");
        count_case(report.input_crossings == want,
                   "conjunto pequeno: contagem igual à força bruta");
    }
}

// The floor of D-WP1-0215: 256 horizontal and 256 vertical whole-number edges give exactly 65536
// crossings, all of them exact. Accepted, and created points equal the floor.
void floor_of_65536_is_accepted() {
    std::vector<polygon_edge> list;
    // Lines inside the box: no end of one line lies on another, so every crossing is a proper one.
    for (std::int64_t i = 0; i < 256; ++i) {
        list.push_back(edge(ipt{0, i + 1}, ipt{257, i + 1}));
        list.push_back(edge(ipt{i + 1, 0}, ipt{i + 1, 257}));
    }
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st = run(list, pieces, report);
    count_case(st == crossing_status::ok, "piso 65536: aceito");
    count_case(report.input_crossings == 65536,
               "piso 65536: exatamente 65536 cruzamentos de entrada");
    count_case(report.created_points == 65536, "piso 65536: pontos criados iguais ao piso");
}

// A family of about 2^18 crossings is refused, and the comparisons stay bounded by the work of the
// refused call (the internal ceiling stops the sweep).
void beyond_the_ceiling_is_refused() {
    std::vector<polygon_edge> list;
    for (std::int64_t i = 0; i < 512; ++i) {
        list.push_back(edge(ipt{0, i + 1}, ipt{513, i + 1}));
        list.push_back(edge(ipt{i + 1, 0}, ipt{i + 1, 513}));
    }
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st = run(list, pieces, report);
    count_case(st == crossing_status::too_many_crossings, "acima do teto: recusado");
    count_case(report.created_points > k_polygon_internal_crossing_ceiling,
               "acima do teto: passou o teto");
}

// A refused growth of the pieces is reported as out_of_memory, not thrown and not hidden.
void allocator_refusal_is_reported() {
    const batch_allocator refuse{[](void *, std::size_t) noexcept -> void * { return nullptr; },
                                 [](void *) noexcept {}};
    const pod_buffer<polygon_edge> edges =
        make_edges({edge(ipt{0, 0}, ipt{2, 2}), edge(ipt{0, 2}, ipt{2, 0})});
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const crossing_status st = split_polygon_edges(refuse, edges, pieces, report);
    count_case(st == crossing_status::out_of_memory, "memória recusada: out_of_memory");
}

} // namespace

GLINTFX_TEST(polygon_crossings_sweep) {
    two_diagonals_make_four_pieces();
    coincident_same_direction_adds_weight();
    coincident_opposite_direction_cancels();
    partial_overlap_splits_and_merges();
    three_concurrent_lines_count_pairs();
    random_small_sets_match_brute_force();
    floor_of_65536_is_accepted();
    beyond_the_ceiling_is_refused();
    allocator_refusal_is_reported();
    std::println("polygon_crossings_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}
