// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// sweep_side_test.cpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E6 to E8). The side of a sweep
// point against a segment, the order of the segments through that point, and the two comparators of
// the status tree. Every answer is checked against an oracle in whole 64-bit integers, for
// coordinates of magnitude up to 2^10, on a fixed seed. Degenerate cases (points on the segment,
// collinear pairs, vertical segments, a crossing that is a stored point) get families of their own.
// The counter of exact predicate calls is checked on every case that must call one, and on every
// case that must not. Counts are printed (GL-40); a zero count is a failure.

#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_piece.hpp"
#include "draw2d/sweep_side.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

using glintfx::gltfx_vec2_world;
using glintfx::draw2d::cmp_delete;
using glintfx::draw2d::cmp_insert;
using glintfx::draw2d::dir_less_left;
using glintfx::draw2d::dir_less_right;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::side_of_point;
using glintfx::draw2d::sweep_cmp_context;
using glintfx::draw2d::sweep_point;
using glintfx::draw2d::sweep_side_view;

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("sweep_side_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

struct ipt {
    std::int64_t x;
    std::int64_t y;
};

ipt sub(ipt a, ipt b) { return ipt{a.x - b.x, a.y - b.y}; }
std::int64_t cross(ipt a, ipt b) { return a.x * b.y - a.y * b.x; }
int sgn(std::int64_t v) { return (v > 0) - (v < 0); }

gltfx_vec2_world world(ipt p) {
    return gltfx_vec2_world{static_cast<double>(p.x), static_cast<double>(p.y)};
}

// A segment as the sweep keeps it: left is the lexicographically smaller end (E1, polygon_piece).
polygon_piece piece(ipt a, ipt b) {
    if (b.x < a.x || (b.x == a.x && b.y < a.y)) {
        std::swap(a, b);
    }
    return polygon_piece{world(a), world(b), 1};
}

bool vertical(const polygon_piece &p) { return p.left.x == p.right.x; }

ipt left_of(const polygon_piece &p) {
    return ipt{static_cast<std::int64_t>(p.left.x), static_cast<std::int64_t>(p.left.y)};
}
ipt right_of(const polygon_piece &p) {
    return ipt{static_cast<std::int64_t>(p.right.x), static_cast<std::int64_t>(p.right.y)};
}

// Oracle: side of the point p against the line of u (u non-vertical), by the whole cross product.
int oracle_side_point(ipt p, ipt ul, ipt ur) { return sgn(cross(sub(ur, ul), sub(p, ul))); }

// Oracle: side of the crossing of s and t against the line of u. The crossing is computed as an
// explicit rational point, Pn / D, with tau = cross(tl - sl, T) / cross(S, T); the orientation
// against u is then sign(numerator) * sign(D). The code under test factors this differently, on
// purpose.
int oracle_side_crossing(ipt sl, ipt sr, ipt tl, ipt tr, ipt ul, ipt ur) {
    const ipt S = sub(sr, sl);
    const ipt T = sub(tr, tl);
    const std::int64_t D = cross(S, T);
    const std::int64_t N = cross(sub(tl, sl), T);
    const ipt Pn{sl.x * D + S.x * N, sl.y * D + S.y * N};
    const std::int64_t numer = cross(sub(ur, ul), ipt{Pn.x - ul.x * D, Pn.y - ul.y * D});
    return sgn(numer) * sgn(D);
}

// Oracle for dir_less_right with a tie on the smaller id; both segments non-vertical.
bool oracle_dir_right(std::uint32_t x, std::uint32_t y, const polygon_piece &px,
                      const polygon_piece &py) {
    const std::int64_t c = cross(sub(right_of(px), left_of(px)), sub(right_of(py), left_of(py)));
    if (c != 0) {
        return c > 0;
    }
    return x < y;
}

bool oracle_dir_left(std::uint32_t x, std::uint32_t y, const polygon_piece &px,
                     const polygon_piece &py) {
    const std::int64_t c = cross(sub(right_of(px), left_of(px)), sub(right_of(py), left_of(py)));
    if (c != 0) {
        return c < 0;
    }
    return x < y;
}

bool collinear(const polygon_piece &px, const polygon_piece &py) {
    return cross(sub(right_of(px), left_of(px)), sub(right_of(py), left_of(py))) == 0;
}

std::uint32_t lcg_next(std::uint32_t &state, std::uint32_t modulus) {
    state = state * 1664525U + 1013904223U;
    return (state >> 8U) % modulus;
}

// A coordinate in [-range, range]; a small range makes the degenerate cases (zeros) frequent.
std::int64_t coord(std::uint32_t &state, std::int64_t range) {
    return static_cast<std::int64_t>(lcg_next(state, static_cast<std::uint32_t>(2 * range + 1))) -
           range;
}

ipt point(std::uint32_t &state, std::int64_t range) {
    return ipt{coord(state, range), coord(state, range)};
}

// A non-degenerate segment, and the family that decides its range.
polygon_piece random_piece(std::uint32_t &state, std::int64_t range) {
    for (;;) {
        const ipt a = point(state, range);
        const ipt b = point(state, range);
        if (a.x != b.x || a.y != b.y) {
            return piece(a, b);
        }
    }
}

// Sweep point for a crossing of segments s and t (is_crossing) or for a stored point.
sweep_point crossing_of(std::uint32_t s, std::uint32_t t) {
    sweep_point p;
    p.is_crossing = true;
    p.s = s;
    p.t = t;
    return p;
}

sweep_point stored(ipt at) {
    sweep_point p;
    p.at = world(at);
    return p;
}

// Side of a stored point, and of a crossing, against a non-vertical u: oracle agreement, calls
// counted.
void side_matches_oracle() {
    std::uint32_t state = 90210U;
    std::uint64_t calls = 0;
    std::size_t trials = 0;
    std::size_t zeros = 0;
    bool all_ok = true;
    for (std::size_t i = 0; i < 4000; ++i) {
        const std::int64_t range = (i % 2 == 0) ? 1024 : 4;
        polygon_piece u = random_piece(state, range);
        if (vertical(u)) {
            continue;
        }
        const ipt p = point(state, range);
        std::vector<polygon_piece> segs{u};
        sweep_side_view view{segs.data(), &calls};
        const int got = side_of_point(view, stored(p), 0);
        const int want = oracle_side_point(p, left_of(u), right_of(u));
        all_ok = all_ok && got == want;
        zeros += want == 0 ? 1 : 0;
        ++trials;
    }
    std::println("sweep_side_test: lado de ponto float: casos={} zeros={} chamadas={}", trials,
                 zeros, calls);
    count_case(all_ok, "lado de ponto float bate com o oraculo inteiro");
    count_case(calls == trials && trials > 0,
               "lado de ponto float: uma chamada de predicado por caso");
    count_case(zeros > 0, "lado de ponto float: houve casos sobre a reta");
}

void side_of_crossing_matches_oracle() {
    std::uint32_t state = 1234U;
    std::uint64_t calls = 0;
    std::size_t trials = 0;
    std::size_t zeros = 0;
    bool all_ok = true;
    for (std::size_t i = 0; i < 4000; ++i) {
        const std::int64_t range = (i % 2 == 0) ? 1024 : 4;
        const polygon_piece s = random_piece(state, range);
        const polygon_piece t = random_piece(state, range);
        const polygon_piece u = random_piece(state, range);
        if (vertical(u) || collinear(s, t)) {
            continue;
        }
        const ipt sl = left_of(s);
        const ipt sr = right_of(s);
        const ipt tl = left_of(t);
        const ipt tr = right_of(t);
        const ipt ul = left_of(u);
        const ipt ur = right_of(u);
        std::vector<polygon_piece> segs{s, t, u};
        sweep_side_view view{segs.data(), &calls};
        const int got = side_of_point(view, crossing_of(0, 1), 2);
        const int want = oracle_side_crossing(sl, sr, tl, tr, ul, ur);
        all_ok = all_ok && got == want;
        zeros += want == 0 ? 1 : 0;
        ++trials;
    }
    std::println("sweep_side_test: lado de cruzamento: casos={} zeros={} chamadas={}", trials,
                 zeros, calls);
    count_case(all_ok, "lado do cruzamento bate com o oraculo racional inteiro");
    count_case(calls == trials && trials > 0,
               "lado do cruzamento: uma chamada de predicado por caso");
    count_case(zeros > 0, "lado do cruzamento: houve casos sobre a reta");
}

// The crossing (2, 2) of the diagonals of the square 0..4 is a stored point too. Against a set of
// lines, the crossing and the stored point (2, 2) must give the same side, and the oracle the same
// sign.
void representable_crossing_equals_float_point() {
    const polygon_piece s = piece(ipt{0, 0}, ipt{4, 4});
    const polygon_piece t = piece(ipt{0, 4}, ipt{4, 0});
    const ipt lines[][2] = {
        {ipt{0, 1}, ipt{4, 1}},  // below the crossing
        {ipt{0, 2}, ipt{4, 2}},  // through the crossing
        {ipt{0, 3}, ipt{4, 3}},  // above the crossing
        {ipt{1, 0}, ipt{3, 4}},  // steep, through the crossing
        {ipt{-2, 6}, ipt{6, -2}} // through the crossing, other slope
    };
    std::vector<polygon_piece> segs{s, t, polygon_piece{}};
    std::uint64_t calls = 0;
    bool all_ok = true;
    for (const auto &line : lines) {
        segs[2] = piece(line[0], line[1]);
        sweep_side_view view{segs.data(), &calls};
        const int by_cross = side_of_point(view, crossing_of(0, 1), 2);
        const int by_float = side_of_point(view, stored(ipt{2, 2}), 2);
        const int want = oracle_side_point(ipt{2, 2}, left_of(segs[2]), right_of(segs[2]));
        all_ok = all_ok && by_cross == by_float && by_float == want;
    }
    count_case(all_ok, "cruzamento representavel e ponto float dao o mesmo sinal");
}

void vertical_answers_zero_without_a_call() {
    std::vector<polygon_piece> segs{piece(ipt{3, -2}, ipt{3, 5}), piece(ipt{0, 0}, ipt{4, 4}),
                                    piece(ipt{0, 4}, ipt{4, 0})};
    std::uint64_t calls = 0;
    sweep_side_view view{segs.data(), &calls};
    bool all_zero = side_of_point(view, stored(ipt{1, 1}), 0) == 0;
    all_zero = all_zero && side_of_point(view, stored(ipt{-7, 9}), 0) == 0;
    all_zero = all_zero && side_of_point(view, crossing_of(1, 2), 0) == 0;
    count_case(all_zero, "u vertical devolve 0 para ponto float e para cruzamento");
    count_case(calls == 0, "u vertical nao chama predicado");
}

void same_as_crossing_answers_zero_without_a_call() {
    std::vector<polygon_piece> segs{piece(ipt{0, 0}, ipt{4, 4}), piece(ipt{0, 4}, ipt{4, 0}),
                                    piece(ipt{-1, 2}, ipt{5, 2})};
    std::uint64_t calls = 0;
    sweep_side_view view{segs.data(), &calls};
    const bool on_s = side_of_point(view, crossing_of(0, 1), 0) == 0;
    const bool on_t = side_of_point(view, crossing_of(0, 1), 1) == 0;
    count_case(on_s && on_t, "u igual a s ou a t devolve 0");
    count_case(calls == 0, "u igual a s ou a t nao chama predicado");
}

// dir_less_left is the mirror of dir_less_right: for a pair that is not a tie, left(x, y) equals
// right(y, x). For a tie of collinear segments, both answer the smaller id first.
void left_is_mirror_of_right() {
    std::uint32_t state = 777U;
    std::uint64_t calls = 0;
    std::size_t pairs = 0;
    std::size_t ties = 0;
    std::size_t verticals = 0;
    bool all_ok = true;
    for (std::size_t i = 0; i < 3000; ++i) {
        const std::int64_t range = (i % 2 == 0) ? 1024 : 3;
        std::vector<polygon_piece> segs{random_piece(state, range), random_piece(state, range)};
        if (i % 7 == 0) { // collinear with segs[0], shifted: a tie of the direction order
            const ipt l = left_of(segs[0]);
            const ipt r = right_of(segs[0]);
            segs[1] = piece(ipt{l.x + 1, l.y + 1}, ipt{r.x + 1, r.y + 1});
        }
        if (i % 11 == 0) { // a vertical segment at x = 0, the vertical case of the order
            segs[1] = piece(ipt{0, -3}, ipt{0, 4});
        }
        sweep_side_view view{segs.data(), &calls};
        const std::uint32_t x = 0;
        const std::uint32_t y = 1;
        const bool vx = vertical(segs[x]);
        const bool vy = vertical(segs[y]);
        const bool right_xy = dir_less_right(view, x, y);
        const bool right_yx = dir_less_right(view, y, x);
        const bool left_xy = dir_less_left(view, x, y);
        const bool left_yx = dir_less_left(view, y, x);
        ++pairs;
        verticals += (vx || vy) ? 1 : 0;
        // A tie: collinear segments, or two verticals, which share the same line and so the same id
        // order.
        if ((vx && vy) || (!vx && !vy && collinear(segs[x], segs[y]))) {
            ++ties;
            all_ok = all_ok && right_xy == (x < y) && left_xy == (x < y) && right_yx == (y < x) &&
                     left_yx == (y < x);
            continue;
        }
        all_ok = all_ok && left_xy == right_yx && left_yx == right_xy;
        all_ok = all_ok && right_xy != right_yx && left_xy != left_yx;
        if (!vx && !vy) {
            all_ok = all_ok && right_xy == oracle_dir_right(x, y, segs[x], segs[y]) &&
                     left_xy == oracle_dir_left(x, y, segs[x], segs[y]);
        }
    }
    std::println("sweep_side_test: pares={} empates={} com_vertical={} chamadas={}", pairs, ties,
                 verticals, calls);
    count_case(all_ok, "dir_less_left e o espelho de dir_less_right, com desempate pelo id menor");
    count_case(ties > 0, "dir_less: houve empates colineares");
    count_case(calls > 0, "dir_less: chamadas de predicado contadas");
}

void vertical_sorts_last_right_first_left() {
    std::vector<polygon_piece> segs{piece(ipt{3, -2}, ipt{3, 5}), piece(ipt{0, 0}, ipt{4, 4})};
    std::uint64_t calls = 0;
    sweep_side_view view{segs.data(), &calls};
    count_case(!dir_less_right(view, 0, 1),
               "vertical nao vem antes de nao vertical em dir_less_right");
    count_case(dir_less_right(view, 1, 0), "nao vertical vem antes do vertical em dir_less_right");
    count_case(dir_less_left(view, 0, 1), "vertical vem primeiro em dir_less_left");
    count_case(!dir_less_left(view, 1, 0),
               "nao vertical nao vem antes do vertical em dir_less_left");
    count_case(calls == 0, "dir_less com vertical nao chama predicado");
}

// Each exact predicate call adds exactly one; the answers that skip the predicate add none.
void every_predicate_call_counts_one() {
    std::vector<polygon_piece> segs{piece(ipt{0, 0}, ipt{4, 4}), piece(ipt{0, 4}, ipt{4, 0}),
                                    piece(ipt{-1, 2}, ipt{5, 2}), piece(ipt{3, -2}, ipt{3, 5})};
    std::uint64_t calls = 0;
    sweep_side_view view{segs.data(), &calls};
    (void)side_of_point(view, stored(ipt{1, 1}), 2);
    count_case(calls == 1, "lado de ponto float: uma chamada");
    (void)side_of_point(view, crossing_of(0, 1), 2);
    count_case(calls == 2, "lado de cruzamento: uma chamada");
    (void)dir_less_right(view, 0, 2);
    count_case(calls == 3, "dir_less_right: uma chamada");
    (void)dir_less_left(view, 0, 2);
    count_case(calls == 4, "dir_less_left: uma chamada");
    (void)dir_less_left(view, 0, 3);
    count_case(calls == 4, "dir_less_left com vertical: nenhuma chamada");
}

// cmp_insert and cmp_delete: a point above u (side +1) answers +1 whatever x is; below, -1; on u,
// the direction order decides, with the tie on the smaller id. Never 0 for two different ids.
void comparators_follow_the_side_then_the_direction() {
    std::vector<polygon_piece> segs{piece(ipt{0, 0}, ipt{4, 1}), piece(ipt{0, 2}, ipt{4, 0}),
                                    piece(ipt{0, 1}, ipt{4, 1}), piece(ipt{2, -3}, ipt{2, 9})};
    std::uint64_t calls = 0;
    sweep_cmp_context above{sweep_side_view{segs.data(), &calls}, stored(ipt{2, 5})};
    sweep_cmp_context below{sweep_side_view{segs.data(), &calls}, stored(ipt{2, -5})};
    count_case(cmp_insert(&above, 1, 2) > 0 && cmp_delete(&above, 0, 2) > 0,
               "ponto acima de u: comparador devolve +1");
    count_case(cmp_insert(&below, 1, 2) < 0 && cmp_delete(&below, 0, 2) < 0,
               "ponto abaixo de u: comparador devolve -1");
    count_case(cmp_insert(&above, 3, 2) > 0 && cmp_insert(&below, 3, 2) < 0,
               "x vertical: o lado do ponto contra u continua decidindo");
}

void comparators_on_the_line_follow_the_direction() {
    std::vector<polygon_piece> segs{piece(ipt{0, 0}, ipt{4, 4}), piece(ipt{0, 0}, ipt{4, 1}),
                                    piece(ipt{0, 0}, ipt{4, 4})};
    std::uint64_t calls = 0;
    sweep_cmp_context on_line{sweep_side_view{segs.data(), &calls}, stored(ipt{0, 0})};
    const bool insert_ok =
        cmp_insert(&on_line, 1, 0) == (oracle_dir_right(1, 0, segs[1], segs[0]) ? -1 : 1);
    const bool delete_ok =
        cmp_delete(&on_line, 1, 0) == (oracle_dir_left(1, 0, segs[1], segs[0]) ? -1 : 1);
    count_case(insert_ok, "ponto sobre u: cmp_insert segue dir_less_right");
    count_case(delete_ok, "ponto sobre u: cmp_delete segue dir_less_left");
    const bool tie_ok = cmp_insert(&on_line, 0, 2) == -1 && cmp_insert(&on_line, 2, 0) == 1;
    count_case(tie_ok, "ponto sobre u, empate colinear: o id menor vem antes");
}

void comparators_never_answer_zero_for_two_ids() {
    std::uint32_t state = 4242U;
    std::uint64_t calls = 0;
    std::size_t trials = 0;
    bool never_zero = true;
    for (std::size_t i = 0; i < 2000; ++i) {
        std::vector<polygon_piece> segs{random_piece(state, 6), random_piece(state, 6)};
        sweep_cmp_context context{sweep_side_view{segs.data(), &calls}, stored(point(state, 6))};
        never_zero =
            never_zero && cmp_insert(&context, 0, 1) != 0 && cmp_delete(&context, 0, 1) != 0;
        never_zero =
            never_zero && cmp_insert(&context, 1, 0) != 0 && cmp_delete(&context, 1, 0) != 0;
        ++trials;
    }
    std::println("sweep_side_test: comparadores: casos={} chamadas={}", trials, calls);
    count_case(never_zero, "comparadores nunca devolvem 0 para ids diferentes");
}

} // namespace

GLINTFX_TEST(sweep_side_test_main) {
    side_matches_oracle();
    side_of_crossing_matches_oracle();
    representable_crossing_equals_float_point();
    vertical_answers_zero_without_a_call();
    same_as_crossing_answers_zero_without_a_call();
    left_is_mirror_of_right();
    vertical_sorts_last_right_first_left();
    every_predicate_call_counts_one();
    comparators_follow_the_side_then_the_direction();
    comparators_on_the_line_follow_the_direction();
    comparators_never_answer_zero_for_two_ids();
    std::println("sweep_side_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}
