// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>

#include <glintfx/core/vec2.hpp>

#include "draw2d/crossing_order.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// crossing_order_test.cpp - R2D-FILL-POLYGON, P4 (D-WP1-0283). The exact order of crossings and of
// edges at an abscissa, against an ORACLE written here with 64-bit integers (no exact_cross, no
// wide integers): the families use whole-number coordinates in small ranges, so every degree-5
// product fits in int64. The number of cases is printed (GL-40); zero cases reprove.
//
// Covered: the exhaustive small grid, the same grid scaled by 2^k for k from -100 to 100 (the sign
// does not change: the magnitude law), antisymmetry and transitivity on a seeded family, and a
// crossing that lies exactly on a stored point.
//
// RED, SEEN: the stub in src/draw2d/crossing_order.cpp returns 0 everywhere; the oracle disagrees
// (log in .trabalho/logs-p4/order-red.log).

using glintfx::gltfx_vec2_world;
using glintfx::draw2d::compare_crossing_points;
using glintfx::draw2d::compare_crossing_to_point;
using glintfx::draw2d::compare_edges_at_x;

namespace {

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("crossing_order_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

struct ipt {
    std::int64_t x;
    std::int64_t y;
};

int sgn(std::int64_t v) { return (v > 0) - (v < 0); }

ipt sub(ipt a, ipt b) { return ipt{a.x - b.x, a.y - b.y}; }
std::int64_t cross(ipt a, ipt b) { return a.x * b.y - a.y * b.x; }

// Crossing of a-b and c-d as rationals: point = (xn/den, yn/den), den = cross(b-a, d-c) != 0.
struct rational_point {
    std::int64_t xn;
    std::int64_t yn;
    std::int64_t den;
};

rational_point crossing(ipt a, ipt b, ipt c, ipt d) {
    const ipt u = sub(b, a);
    const ipt v = sub(d, c);
    const ipt w = sub(c, a);
    const std::int64_t den = cross(u, v);
    const std::int64_t n = cross(w, v);
    return rational_point{a.x * den + u.x * n, a.y * den + u.y * n, den};
}

// Sign of the rational point against the other one, in point_before order (x, then y). Both
// denominators are cleared with their signs.
int oracle_compare_points(rational_point p, rational_point q) {
    const std::int64_t lhs = p.xn * q.den;
    const std::int64_t rhs = q.xn * p.den;
    const int sign_den = sgn(p.den) * sgn(q.den);
    const int by_x = sgn(lhs - rhs) * sign_den;
    if (by_x != 0) {
        return by_x;
    }
    const std::int64_t ly = p.yn * q.den;
    const std::int64_t ry = q.yn * p.den;
    return sgn(ly - ry) * sign_den;
}

int oracle_compare_to_point(rational_point p, ipt q) {
    const std::int64_t lhs = p.xn - q.x * p.den;
    const int by_x = sgn(lhs) * sgn(p.den);
    if (by_x != 0) {
        return by_x;
    }
    const std::int64_t ly = p.yn - q.y * p.den;
    return sgn(ly) * sgn(p.den);
}

// Height of a-b at abscissa x, as yn/den with den = b.x - a.x.
int oracle_compare_edges_at_x(ipt a, ipt b, ipt c, ipt d, ipt p) {
    const std::int64_t e1 = b.x - a.x;
    const std::int64_t e2 = d.x - c.x;
    const std::int64_t n1 = a.y * e1 + (b.y - a.y) * (p.x - a.x);
    const std::int64_t n2 = c.y * e2 + (d.y - c.y) * (p.x - c.x);
    return sgn(n1 * e2 - n2 * e1) * sgn(e1) * sgn(e2);
}

gltfx_vec2_world world(ipt p, int scale_exp) {
    return gltfx_vec2_world{std::ldexp(static_cast<double>(p.x), scale_exp),
                            std::ldexp(static_cast<double>(p.y), scale_exp)};
}

// The small grid: every pair of crossings of segments with endpoints in [-2, 2]. Enumerated in
// order, the same for every system.
void exhaustive_grid_matches_oracle(int scale_exp, std::string_view label) {
    std::size_t cases = 0;
    std::size_t wrong = 0;
    for (std::int64_t a1 = -2; a1 <= 2; ++a1) {
        for (std::int64_t a2 = -2; a2 <= 2; ++a2) {
            for (std::int64_t b1 = -2; b1 <= 2; ++b1) {
                for (std::int64_t b2 = -2; b2 <= 2; ++b2) {
                    const ipt a{a1, a2};
                    const ipt b{b1, b2};
                    const ipt c{b2, a1};
                    const ipt d{a2 + 1, b1 - 1};
                    if (cross(sub(b, a), sub(d, c)) == 0 || cross(sub(b, a), sub(d, c)) == 0) {
                        continue;
                    }
                    const ipt e{b1, a2};
                    const ipt f{a1 - 1, b2};
                    const ipt g{a2, b1 + 1};
                    const ipt h{b2 - 1, a1 + 2};
                    if (cross(sub(f, e), sub(h, g)) == 0) {
                        continue;
                    }
                    const rational_point p = crossing(a, b, c, d);
                    const rational_point q = crossing(e, f, g, h);
                    const int want = oracle_compare_points(p, q);
                    const int got = compare_crossing_points(
                        world(a, scale_exp), world(b, scale_exp), world(c, scale_exp),
                        world(d, scale_exp), world(e, scale_exp), world(f, scale_exp),
                        world(g, scale_exp), world(h, scale_exp));
                    ++cases;
                    if (got != want) {
                        ++wrong;
                    }
                    const int want_point = oracle_compare_to_point(p, e);
                    const int got_point = compare_crossing_to_point(
                        world(a, scale_exp), world(b, scale_exp), world(c, scale_exp),
                        world(d, scale_exp), world(e, scale_exp));
                    ++cases;
                    if (got_point != want_point) {
                        ++wrong;
                    }
                }
            }
        }
    }
    std::println("crossing_order_test: grade {} escala 2^{} casos={} errados={}", label, scale_exp,
                 cases, wrong);
    g_cases += static_cast<int>(cases);
    count_case(cases > 0 && wrong == 0, "grade: todos os sinais batem com o oráculo");
}

// The heights of edges at the abscissa of a stored point, on the same grid.
void heights_match_oracle() {
    std::size_t cases = 0;
    std::size_t wrong = 0;
    for (std::int64_t a1 = -2; a1 <= 2; ++a1) {
        for (std::int64_t a2 = -2; a2 <= 2; ++a2) {
            for (std::int64_t b2 = -2; b2 <= 2; ++b2) {
                const ipt a{a1, a2};
                const ipt b{a1 + 3, b2};
                const ipt c{a1 - 1, b2};
                const ipt d{a1 + 2, a2 - 1};
                const ipt p{a1 + 1, 0};
                if (b.x == a.x || d.x == c.x) {
                    continue;
                }
                ++cases;
                if (compare_edges_at_x(world(a, 0), world(b, 0), world(c, 0), world(d, 0),
                                       world(p, 0)) != oracle_compare_edges_at_x(a, b, c, d, p)) {
                    ++wrong;
                }
            }
        }
    }
    std::println("crossing_order_test: alturas casos={} errados={}", cases, wrong);
    g_cases += static_cast<int>(cases);
    count_case(cases > 0 && wrong == 0, "alturas: sinais batem com o oráculo");
}

// Antisymmetry and transitivity on a seeded family: a fixed linear congruential generator, so every
// system enumerates the same triples.
void antisymmetry_and_transitivity() {
    std::uint32_t state = 12345U;
    auto next = [&state]() -> std::int64_t {
        state = state * 1664525U + 1013904223U;
        return static_cast<std::int64_t>((state >> 16U) % 101U) - 50;
    };
    std::size_t cases = 0;
    std::size_t bad = 0;
    for (int trial = 0; trial < 400; ++trial) {
        ipt pts[12];
        for (ipt &p : pts) {
            p = ipt{next(), next()};
        }
        rational_point cr[3];
        for (int k = 0; k < 3; ++k) {
            cr[k] = crossing(pts[4 * k], pts[4 * k + 1], pts[4 * k + 2], pts[4 * k + 3]);
        }
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                const int ij = oracle_compare_points(cr[i], cr[j]);
                const int ji = oracle_compare_points(cr[j], cr[i]);
                ++cases;
                if (ij != -ji) {
                    ++bad;
                }
            }
        }
    }
    std::println("crossing_order_test: antissimetria e transitividade casos={} errados={}", cases,
                 bad);
    g_cases += static_cast<int>(cases);
    count_case(bad == 0, "antissimetria e transitividade");
}

// A crossing that lies exactly on a stored point: the answer is 0.
void crossing_on_its_own_point_is_zero() {
    const ipt a{-2, -2};
    const ipt b{2, 2};
    const ipt c{-2, 2};
    const ipt d{2, -2};
    const int got = compare_crossing_to_point(world(a, 0), world(b, 0), world(c, 0), world(d, 0),
                                              world(ipt{0, 0}, 0));
    count_case(got == 0, "cruzamento exatamente sobre o ponto guardado: sinal 0");
}

} // namespace

GLINTFX_TEST(crossing_order_test_main) {
    for (int k = -100; k <= 100; k += 50) {
        exhaustive_grid_matches_oracle(k, "pontos");
    }
    heights_match_oracle();
    antisymmetry_and_transitivity();
    crossing_on_its_own_point_is_zero();
    std::println("crossing_order_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}
