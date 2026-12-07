// SPDX-License-Identifier: AGPL-3.0-or-later
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/vec2.hpp>

#include "draw2d/exact_cross.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/sweep_wave.hpp"
#include "draw2d/sweep_wave_result.hpp"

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

// The sanitizer subset (Emenda 26, Emenda 28): under AddressSanitizer the two repeated scenes of
// cost_families go out (grade_65536 repeats floor_of_65536_is_accepted; grade_2^18 is the refused
// scene that the ceiling executable now holds). Off the sanitizer every case runs.
#if defined(__SANITIZE_ADDRESS__)
constexpr bool k_built_under_asan = true;
#else
constexpr bool k_built_under_asan = false;
#endif
// The subset runs when the BUILD is under ASan. The floor reads the build, never the switch alone:
// a switch forced on in a normal build must fail the floor (SZ2, Emenda 26).
constexpr bool k_sanitizer_subset = k_built_under_asan;

// Scene floor (Emenda 26, condition 3): a scene is one entry of the sweep list or one cost family.
// The full run has 19 scenes; the sanitizer subset has 17 (grade_65536 and grade_2^18 out). The
// count is decided here, so a scene that goes missing from either mode is a red test.
constexpr int k_full_scenes = 19;
constexpr int k_sanitizer_scenes = 17;
int g_scenes = 0;

template <typename Scene> void run_scene(Scene scene) {
    ++g_scenes;
    scene();
}

// A buffer that gives its block back on every exit path. The product hands the blocks it gives to
// its caller, so a test that drops one is a leak the sanitizer counts (the same rule as 9e008c9a).
template <typename T> struct owned_buffer : pod_buffer<T> {
    owned_buffer() = default;
    owned_buffer(const owned_buffer &) = delete;
    owned_buffer &operator=(const owned_buffer &) = delete;
    owned_buffer &operator=(owned_buffer &&) = delete;
    owned_buffer(owned_buffer &&other) noexcept {
        this->data = other.data;
        this->size = other.size;
        this->capacity = other.capacity;
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }
    ~owned_buffer() { default_batch_allocator().release(this->data); }
};
using owned_edges = owned_buffer<polygon_edge>;
using owned_pieces = owned_buffer<polygon_piece>;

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
owned_edges make_edges(const std::vector<polygon_edge> &list) {
    owned_edges out;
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
    const owned_edges edges = make_edges(list);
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
    owned_pieces pieces;
    crossing_report report;
    const crossing_status st =
        run({edge(ipt{0, 0}, ipt{2, 2}), edge(ipt{0, 2}, ipt{2, 0})}, pieces, report);
    count_case(st == crossing_status::ok, "diagonais: estado ok");
    count_case(report.input_crossings == 1, "diagonais: um cruzamento de entrada");
    count_case(pieces.size == 4, "diagonais: quatro pedaços");
}

// Two identical edges in the same direction: one piece of weight two.
void coincident_same_direction_adds_weight() {
    owned_pieces pieces;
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
    owned_pieces pieces;
    crossing_report report;
    const crossing_status st =
        run({edge(ipt{0, 0}, ipt{2, 0}), edge(ipt{2, 0}, ipt{0, 0})}, pieces, report);
    count_case(st == crossing_status::ok, "sentidos opostos: estado ok");
    count_case(pieces.size == 0, "sentidos opostos: nenhum pedaço");
}

// Partial overlap: the start and the end of the overlap split the two edges; the overlap is one
// piece of weight two, the rest are of weight one.
void partial_overlap_splits_and_merges() {
    owned_pieces pieces;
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
    owned_pieces pieces;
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
        owned_pieces pieces;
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
    owned_pieces pieces;
    crossing_report report;
    const crossing_status st = run(list, pieces, report);
    count_case(st == crossing_status::ok, "piso 65536: aceito");
    count_case(report.input_crossings == 65536,
               "piso 65536: exatamente 65536 cruzamentos de entrada");
    count_case(report.created_points == 65536, "piso 65536: pontos criados iguais ao piso");
}

// A refused growth of the pieces is reported as out_of_memory, not thrown and not hidden.
void allocator_refusal_is_reported() {
    const batch_allocator refuse{[](void *, std::size_t) noexcept -> void * { return nullptr; },
                                 [](void *) noexcept {}};
    const owned_edges edges = make_edges({edge(ipt{0, 0}, ipt{2, 2}), edge(ipt{0, 2}, ipt{2, 0})});
    owned_pieces pieces;
    crossing_report report;
    const crossing_status st = split_polygon_edges(refuse, edges, pieces, report);
    count_case(st == crossing_status::out_of_memory, "memória recusada: out_of_memory");
}

// Single-precision coordinates M + n * ulp(M), with M a power of two: ulp(M) = M * 2^-23 (exact).
double ulp_at(double m) { return m * 0x1p-23; }
gltfx_vec2_world at_units(double m, std::int64_t x, std::int64_t y) {
    return gltfx_vec2_world{m + static_cast<double>(x) * ulp_at(m),
                            m + static_cast<double>(y) * ulp_at(m)};
}

// k edges that all leave one wide fan around one point: every pair crosses once, the rounding moves
// the crossings, and the moved points cross more edges. The family of D-WP1-0281, v2, at small
// size.
std::vector<polygon_edge> fan_family(std::int64_t k, double m) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(k));
    for (std::int64_t i = 0; i < k; ++i) {
        list.push_back(
            polygon_edge{at_units(m, -1000 - i, i - 128), at_units(m, 1000, 1 - (i - 128))});
    }
    return list;
}

// k lines of each direction, nearly parallel to the axes and over a common box, in single
// precision.
std::vector<polygon_edge> lattice_family(std::int64_t k, double m) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(2 * k));
    for (std::int64_t i = 0; i < k; ++i) {
        list.push_back(polygon_edge{at_units(m, -4096, i - 1543), at_units(m, 4096, i + 1543)});
        list.push_back(polygon_edge{at_units(m, i - 1543, -4096), at_units(m, i + 1543, 4096)});
    }
    return list;
}

// Two output pieces conflict when they cross properly, or when an end of one lies on the other and
// is not their shared end. Orientations are exact (exact_cross); every pair is compared, no sweep
// logic.
int orientation(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world c) {
    return glintfx::draw2d::exact_cross(a, b, a, c).sign;
}

bool on_closed_segment(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world c) {
    return orientation(a, b, c) == 0 && std::min(a.x, b.x) <= c.x && c.x <= std::max(a.x, b.x) &&
           std::min(a.y, b.y) <= c.y && c.y <= std::max(a.y, b.y);
}

// An end of one piece lies on the other piece and is not one of the other's ends (a touch, or the
// end of an overlap). A shared end is not a conflict.
bool touches(gltfx_vec2_world end, const polygon_piece &other) {
    return on_closed_segment(other.left, other.right, end) && !same_point(end, other.left) &&
           !same_point(end, other.right);
}

bool pieces_conflict(const polygon_piece &p, const polygon_piece &q) {
    const int o1 = orientation(p.left, p.right, q.left);
    const int o2 = orientation(p.left, p.right, q.right);
    const int o3 = orientation(q.left, q.right, p.left);
    const int o4 = orientation(q.left, q.right, p.right);
    if (o1 * o2 < 0 && o3 * o4 < 0) {
        return true;
    }
    return touches(p.left, q) || touches(p.right, q) || touches(q.left, p) || touches(q.right, p);
}

// The accepted families leave pieces that never cross, and never overlap without being joined.
void accepted_output_has_no_conflicting_pieces() {
    std::size_t families = 0;
    std::size_t pairs = 0;
    std::size_t conflicts = 0;
    const auto check = [&](const std::vector<polygon_edge> &list) {
        owned_pieces pieces;
        crossing_report report;
        if (run(list, pieces, report) != crossing_status::ok) {
            return;
        }
        ++families;
        for (std::size_t i = 0; i < pieces.size; ++i) {
            for (std::size_t j = i + 1; j < pieces.size; ++j) {
                ++pairs;
                if (pieces_conflict(pieces.data[i], pieces.data[j])) {
                    ++conflicts;
                }
            }
        }
    };
    check(fan_family(3, 0x1p24));
    for (std::int64_t k : {2, 4, 8, 16}) {
        check(lattice_family(k, 0x1p24));
    }
    count_case(families > 0, "saida sem par em conflito: familias conferidas nao zero");
    count_case(pairs > 0, "saida sem par em conflito: pares conferidos nao zero");
    std::println("polygon_crossings_test: saida conferida familias={} pares={} conflitos={}",
                 families, pairs, conflicts);
    count_case(conflicts == 0, "saida sem par em conflito: nenhum cruzamento nem sobreposicao");
}

// A fan of three edges: the first wave finds the three crossings, the rounding moves them, and the
// second wave finds two crossings that did not exist (created points 5 over input 3). Accepted, the
// same at every magnitude, because the family is the same instance scaled by a power of two.
void fan_of_three_needs_a_second_wave() {
    crossing_report small;
    crossing_report big;
    owned_pieces pieces_small;
    owned_pieces pieces_big;
    const crossing_status st_small = run(fan_family(3, 0x1p24), pieces_small, small);
    const crossing_status st_big = run(fan_family(3, 0x1p40), pieces_big, big);
    count_case(st_small == crossing_status::ok, "fan de 3: aceito");
    count_case(small.input_crossings == 3, "fan de 3: tres cruzamentos de entrada");
    count_case(small.rounds >= 2 && small.created_points > small.input_crossings,
               "fan de 3: a segunda onda acha cruzamento novo");
    count_case(!small.wave_limit_hit, "fan de 3: o limite de ondas nao e atingido");
    count_case(st_big == st_small && big.created_points == small.created_points &&
                   big.rounds == small.rounds && big.input_crossings == small.input_crossings,
               "fan de 3: mesmo resultado em 2^24 e 2^40");
    std::println("polygon_crossings_test: fan de 3 entrada={} criados={} ondas={}",
                 small.input_crossings, small.created_points, small.rounds);
}

// A fan of four edges still moves a point in the third wave: W_max = 3 refuses the call, and says
// so.
void fan_of_four_needs_a_fourth_wave_and_is_refused() {
    crossing_report report;
    owned_pieces pieces;
    const crossing_status st = run(fan_family(4, 0x1p24), pieces, report);
    count_case(st == crossing_status::too_many_crossings, "fan de 4: recusado");
    count_case(report.wave_limit_hit, "fan de 4: limite de ondas marcado");
    count_case(report.rounds == 3, "fan de 4: exatamente tres ondas antes da recusa");
}

// The cost of one wave is the sum of every counted step (D-WP1-0280, item 1): queue comparisons,
// exact predicate calls, AA node visits and pair classifications. Each part is read on its own, and
// the total must be their sum, so a step left out of the total is caught.
void wave_cost_counts_every_step() {
    const std::vector<polygon_edge> list = fan_family(3, 0x1p24);
    owned_pieces pieces;
    for (const polygon_edge &e : list) {
        const polygon_piece piece{e.from, e.to, 1};
        const bool room = glintfx::draw2d::ensure_room(default_batch_allocator(), pieces, 1);
        GLINTFX_CHECK(room);
        pieces.data[pieces.size++] = piece;
    }
    std::sort(pieces.data, pieces.data + pieces.size, glintfx::draw2d::piece_before);
    glintfx::draw2d::wave_result wr;
    const glintfx::draw2d::wave_status st =
        glintfx::draw2d::run_sweep_wave(default_batch_allocator(), pieces, wr);
    std::println(
        "polygon_crossings_test: custo da onda fan de 3 comparacoes={} fila={} predicados={} "
        "visitas={} classificacoes={}",
        wr.comparisons, wr.queue_comparisons, wr.predicate_calls, wr.tree_visits,
        wr.classify_calls);
    count_case(st == glintfx::draw2d::wave_status::ok, "custo: onda aceita");
    count_case(wr.tree_visits > 0 && wr.classify_calls > 0,
               "custo: visitas da arvore e classificacoes sao contadas");
    count_case(wr.comparisons ==
                   wr.queue_comparisons + wr.predicate_calls + wr.tree_visits + wr.classify_calls,
               "custo: o total e a soma de todo passo contado");
    glintfx::draw2d::release_wave_result(default_batch_allocator(), wr);
}

// The cost families of D-WP1-0280, item 3, run on the sweep itself. Each call prints n, c, the
// cost, the limit 64 (n + c) ceil(log2(n + c + 2)), the waves and the time. A refused call takes c
// as the internal ceiling (item 2).
std::uint64_t ceil_log2_of(std::uint64_t s) {
    std::uint64_t lg = 0;
    while ((std::uint64_t{1} << lg) < s) {
        ++lg;
    }
    return lg;
}

bool has_conflicting_pair(const pod_buffer<polygon_piece> &pieces) {
    for (std::size_t i = 0; i < pieces.size; ++i) {
        for (std::size_t j = i + 1; j < pieces.size; ++j) {
            if (pieces_conflict(pieces.data[i], pieces.data[j])) {
                return true;
            }
        }
    }
    return false;
}

void check_cost(const char *name, const std::vector<polygon_edge> &list, bool expect_ok) {
    ++g_scenes;
    const owned_edges edges = make_edges(list);
    owned_pieces pieces;
    crossing_report report;
    const auto t0 = std::chrono::steady_clock::now();
    const crossing_status st =
        split_polygon_edges(default_batch_allocator(), edges, pieces, report);
    const auto t1 = std::chrono::steady_clock::now();
    const std::uint64_t n = list.size();
    const std::uint64_t c = st == crossing_status::ok
                                ? report.created_points
                                : static_cast<std::uint64_t>(k_polygon_internal_crossing_ceiling);
    const std::uint64_t limit = 64 * (n + c) * ceil_log2_of(n + c + 2);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    std::println(
        "polygon_crossings_test: custo {} n={} c={} entrada={} custo={} limite={} ondas={} "
        "limite_ondas={} ms={} aceita={}",
        name, n, c, report.input_crossings, report.comparisons, limit, report.rounds,
        report.wave_limit_hit ? 1 : 0, ms, st == crossing_status::ok ? 1 : 0);
    count_case(st == (expect_ok ? crossing_status::ok : crossing_status::too_many_crossings),
               "custo: status esperado da familia");
    count_case(report.comparisons <= limit, "custo: dentro de 64 (n + c) ceil(log2(n + c + 2))");
    count_case(!report.order_fault, "custo: falha interna de ordem nunca aparece");
    if (st == crossing_status::ok && pieces.size <= 4096) {
        count_case(!has_conflicting_pair(pieces), "custo: saida sem par em conflito (forca bruta)");
    }
}

// A convex chain: the parabola (i, i^2) joined in order, no two edges cross.
std::vector<polygon_edge> convex_family(std::int64_t n) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(n));
    for (std::int64_t i = 0; i < n; ++i) {
        list.push_back(edge(ipt{i, i * i}, ipt{i + 1, (i + 1) * (i + 1)}));
    }
    return list;
}

// Comb: n disjoint vertical teeth.
std::vector<polygon_edge> comb_family(std::int64_t n) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(n));
    for (std::int64_t i = 0; i < n; ++i) {
        list.push_back(edge(ipt{2 * i, 0}, ipt{2 * i, 10}));
    }
    return list;
}

// Concentric squares (the spiral's rings): nested boundaries, no two edges cross.
std::vector<polygon_edge> rings_family(std::int64_t rings) {
    std::vector<polygon_edge> list;
    for (std::int64_t k = 1; k <= rings; ++k) {
        list.push_back(edge(ipt{-k, -k}, ipt{k, -k}));
        list.push_back(edge(ipt{k, -k}, ipt{k, k}));
        list.push_back(edge(ipt{k, k}, ipt{-k, k}));
        list.push_back(edge(ipt{-k, k}, ipt{-k, -k}));
    }
    return list;
}

// Thin rectangles stacked with a 1-unit gap: 2^13 of them, width 2^20, height 1, no crossings.
std::vector<polygon_edge> bands_family(std::int64_t count) {
    std::vector<polygon_edge> list;
    const std::int64_t w = 1048576; // 2^20
    for (std::int64_t k = 0; k < count; ++k) {
        const std::int64_t y = 2 * k;
        list.push_back(edge(ipt{0, y}, ipt{w, y}));
        list.push_back(edge(ipt{w, y}, ipt{w, y + 1}));
        list.push_back(edge(ipt{w, y + 1}, ipt{0, y + 1}));
        list.push_back(edge(ipt{0, y + 1}, ipt{0, y}));
    }
    return list;
}

void cost_families() {
    check_cost("convexo_2^16", convex_family(65536), true);
    check_cost("pente_2^14", comb_family(16384), true);
    check_cost("aneis_2^14", rings_family(4096), true);
    check_cost("faixas_2^13", bands_family(8192), true);
    if (!k_sanitizer_subset) {
        check_cost("grade_65536", lattice_family(256, 0x1p24), true);
        check_cost("grade_2^18", lattice_family(512, 0x1p24), false);
    }
}

} // namespace

GLINTFX_TEST(polygon_crossings_sweep) {
    if (k_sanitizer_subset) {
        std::println(
            "modo sanitizer: subconjunto declarado, {} de {} cenas; fora: grade_65536, grade_2^18",
            k_sanitizer_scenes, k_full_scenes);
    } else {
        std::println("modo completo: {} cenas", k_full_scenes);
    }
    run_scene(two_diagonals_make_four_pieces);
    run_scene(coincident_same_direction_adds_weight);
    run_scene(coincident_opposite_direction_cancels);
    run_scene(partial_overlap_splits_and_merges);
    run_scene(three_concurrent_lines_count_pairs);
    run_scene(random_small_sets_match_brute_force);
    run_scene(floor_of_65536_is_accepted);
    run_scene(allocator_refusal_is_reported);
    run_scene(accepted_output_has_no_conflicting_pieces);
    run_scene(fan_of_three_needs_a_second_wave);
    run_scene(fan_of_four_needs_a_fourth_wave_and_is_refused);
    run_scene(wave_cost_counts_every_step);
    run_scene(cost_families);
    std::println("polygon_crossings_test: casos={} cenas={}", g_cases, g_scenes);
    const int expected_scenes = k_built_under_asan ? k_sanitizer_scenes : k_full_scenes;
    if (g_scenes != expected_scenes) {
        std::println("polygon_crossings_test: FALHOU piso de cenas, {} em vez de {}", g_scenes,
                     expected_scenes);
    }
    GLINTFX_CHECK(g_scenes == expected_scenes);
    GLINTFX_CHECK(g_cases > 0);
}
