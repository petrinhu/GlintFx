// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstdint>
#include <print>
#include <string_view>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_pair.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_pair_test.cpp - R2D-FILL-POLYGON, P4 (D-WP1-0215 unit). classify_pair() against an ORACLE
// that does not use exact_cross: the segments have integer coordinates in [0, 3], and the oracle
// works with the parameters t and u of the two lines as exact rationals (64-bit integers). Every
// ordered pair of distinct endpoints is enumerated; the number of pairs is printed (GL-40).
//
// RED, SEEN: the stub in src/draw2d/polygon_pair.cpp decides nothing, so the counts disagree (log
// in .trabalho/logs-p4/pair-red.log).

using glintfx::gltfx_vec2_world;
using glintfx::draw2d::classify_pair;
using glintfx::draw2d::pair_outcome;
using glintfx::draw2d::polygon_edge;

namespace {

int g_cases = 0;

struct ipt {
    std::int64_t x;
    std::int64_t y;
};

ipt sub(ipt a, ipt b) { return ipt{a.x - b.x, a.y - b.y}; }
std::int64_t cross(ipt a, ipt b) { return a.x * b.y - a.y * b.x; }
std::int64_t dot(ipt a, ipt b) { return a.x * b.x + a.y * b.y; }

// The oracle's answer for one pair: the counted unit, and how many of its splits go to each edge.
struct expect {
    std::uint32_t counted = 0;
    std::uint32_t split_count = 0;
};

// Crossing or touch, decided with the rational parameters t = tn/den and u = un/den (den > 0).
expect parametric(ipt p0, ipt r, ipt q0, ipt s, std::int64_t den) {
    const ipt w = sub(q0, p0);
    std::int64_t tn = cross(w, s);
    std::int64_t un = cross(w, r);
    if (den < 0) {
        den = -den;
        tn = -tn;
        un = -un;
    }
    if (tn < 0 || tn > den || un < 0 || un > den) {
        return expect{};
    }
    const bool t_end = tn == 0 || tn == den;
    const bool u_end = un == 0 || un == den;
    if (t_end && u_end) {
        return expect{0, 0}; // shared endpoint only
    }
    if (!t_end && !u_end) {
        return expect{1, 2}; // proper crossing: both edges are split at the rounded point
    }
    return expect{1, 1}; // one endpoint strictly inside the other edge
}

// Collinear: the endpoints that fall strictly inside the other edge, each counted once.
expect collinear(ipt p0, ipt r, ipt q0, ipt s) {
    const std::int64_t len_p = dot(r, r);
    const std::int64_t len_q = dot(s, s);
    const std::int64_t x0 = dot(sub(q0, p0), r);
    const std::int64_t x1 = dot(sub(ipt{q0.x + s.x, q0.y + s.y}, p0), r);
    const std::int64_t y0 = dot(sub(p0, q0), s);
    const std::int64_t y1 = dot(sub(ipt{p0.x + r.x, p0.y + r.y}, q0), s);
    std::uint32_t n = 0;
    n += (x0 > 0 && x0 < len_p) + (x1 > 0 && x1 < len_p);
    n += (y0 > 0 && y0 < len_q) + (y1 > 0 && y1 < len_q);
    return expect{n, n};
}

expect oracle(ipt p0, ipt p1, ipt q0, ipt q1) {
    const ipt r = sub(p1, p0);
    const ipt s = sub(q1, q0);
    const std::int64_t den = cross(r, s);
    if (den != 0) {
        return parametric(p0, r, q0, s, den);
    }
    if (cross(sub(q0, p0), r) != 0) {
        return expect{};
    }
    return collinear(p0, r, q0, s);
}

polygon_edge edge(ipt a, ipt b) {
    return polygon_edge{gltfx_vec2_world{static_cast<double>(a.x), static_cast<double>(a.y)},
                        gltfx_vec2_world{static_cast<double>(b.x), static_cast<double>(b.y)}};
}

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("polygon_pair_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// Every ordered pair of distinct endpoints in the grid [0,3]^2 against every other one: the counts
// of classify_pair() must equal the oracle's, and so must the number of splits.
void exhaustive_small_grid() {
    constexpr int side = 4;
    for (int a = 0; a < side * side; ++a) {
        for (int b = 0; b < side * side; ++b) {
            for (int c = 0; c < side * side; ++c) {
                for (int d = 0; d < side * side; ++d) {
                    const ipt p0{a % side, a / side};
                    const ipt p1{b % side, b / side};
                    const ipt q0{c % side, c / side};
                    const ipt q1{d % side, d / side};
                    if (a == b || c == d) {
                        continue;
                    }
                    const expect want = oracle(p0, p1, q0, q1);
                    const pair_outcome got = classify_pair(edge(p0, p1), edge(q0, q1));
                    count_case(got.counted == want.counted && got.split_count == want.split_count,
                               "grade pequena");
                }
            }
        }
    }
}

// The proper crossing of the two diagonals of the unit square: one counted, two splits, the rounded
// point next to the exact centre (1, 1) and written in single precision.
void diagonal_crossing_is_one_point() {
    const pair_outcome got = classify_pair(edge(ipt{0, 0}, ipt{2, 2}), edge(ipt{0, 2}, ipt{2, 0}));
    count_case(got.counted == 1 && got.split_count == 2, "diagonais: um cruzamento, duas divisões");
    const gltfx_vec2_world c = got.splits[0].point;
    count_case(std::fabs(c.x - 1.0) < 1e-6 && std::fabs(c.y - 1.0) < 1e-6,
               "diagonais: ponto em (1,1)");
    count_case(static_cast<double>(static_cast<float>(c.x)) == c.x, "diagonais: ponto em float");
}

} // namespace

GLINTFX_TEST(polygon_pair_test_main) {
    exhaustive_small_grid();
    diagonal_crossing_is_one_point();
    std::println("polygon_pair_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}
