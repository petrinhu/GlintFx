// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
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
using glintfx::draw2d::side_of_crossing;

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
int oracle_compare_points(const rational_point &p, const rational_point &q) {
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

int oracle_compare_to_point(const rational_point &p, const ipt &q) {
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
    const auto next = [&state]() -> std::int64_t {
        state = state * 1664525U + 1013904223U;
        return static_cast<std::int64_t>((state >> 16U) % 101U) - 50;
    };
    std::size_t cases = 0;
    std::size_t bad = 0;
    for (int trial = 0; trial < 400; ++trial) {
        ipt pts[12]{};
        for (ipt &p : pts) {
            p = ipt{next(), next()};
        }
        rational_point cr[3];
        for (int k = 0; k < 3; ++k) {
            const auto b = 4U * static_cast<std::size_t>(k);
            cr[k] = crossing(pts[b], pts[b + 1], pts[b + 2], pts[b + 3]);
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

// side_of_crossing(s, t, u): the side of the crossing of s and t against the line of u. The oracle
// finds the crossing by Cramer's rule on the two lines n.p = c (a formula of its own, not the one
// the predicate uses), so degree 4 stays inside int64 for |coord| <= 2^10.
int oracle_side_of_crossing(ipt sl, ipt sr, ipt tl, ipt tr, ipt ul, ipt ur) {
    const ipt ns{-(sr.y - sl.y), sr.x - sl.x};
    const ipt nt{-(tr.y - tl.y), tr.x - tl.x};
    const std::int64_t cs = ns.x * sl.x + ns.y * sl.y;
    const std::int64_t ct = nt.x * tl.x + nt.y * tl.y;
    const std::int64_t den = ns.x * nt.y - ns.y * nt.x;
    const std::int64_t xn = cs * nt.y - ns.y * ct;
    const std::int64_t yn = ns.x * ct - cs * nt.x;
    const ipt dir = sub(ur, ul);
    const std::int64_t orient = dir.x * (yn - ul.y * den) - dir.y * (xn - ul.x * den);
    return sgn(orient) * sgn(den);
}

// Grid, seeded family and exact ties, each scaled by 2^k: the sign must match the oracle, and the
// tie (u through the crossing) must answer 0, and one unit off must not.
void side_of_crossing_matches_oracle(int scale_exp) {
    std::size_t cases = 0;
    std::size_t wrong = 0;
    std::size_t ties = 0;
    std::size_t nudged = 0;
    std::uint32_t state = 777U;
    const auto next = [&state]() -> std::int64_t {
        state = state * 1664525U + 1013904223U;
        return static_cast<std::int64_t>((state >> 16U) % 41U) - 20;
    };
    for (int trial = 0; trial < 3000; ++trial) {
        const ipt s0{next(), next()};
        const ipt s1{next(), next()};
        const ipt t0{next(), next()};
        const ipt t1{next(), next()};
        const ipt u0{next(), next()};
        const ipt u1{next(), next()};
        if (cross(sub(s1, s0), sub(t1, t0)) == 0 || (u0.x == u1.x && u0.y == u1.y) ||
            (s0.x == s1.x && s0.y == s1.y)) {
            continue;
        }
        const int want = oracle_side_of_crossing(s0, s1, t0, t1, u0, u1);
        const int got =
            side_of_crossing(world(s0, scale_exp), world(s1, scale_exp), world(t0, scale_exp),
                             world(t1, scale_exp), world(u0, scale_exp), world(u1, scale_exp));
        ++cases;
        if (got != want) {
            ++wrong;
        }
        // The tie: u is the line through the crossing, taken as the segment (c, c + (1, 0)) with
        // the crossing c integral. Then nudging one end by one unit must give a nonzero side.
        const std::int64_t den = cross(sub(s1, s0), sub(t1, t0));
        const std::int64_t num = cross(sub(t0, s0), sub(t1, t0));
        if (num % den != 0) {
            continue;
        }
        const std::int64_t tau = num / den;
        const ipt c{s0.x + tau * (s1.x - s0.x), s0.y + tau * (s1.y - s0.y)};
        if (std::llabs(c.x) > 1024 || std::llabs(c.y) > 1024) {
            continue;
        }
        // u runs through c with c in its middle, so the crossing lies on u: side 0.
        const ipt ua{c.x - 1, c.y - 1};
        const ipt ub{c.x + 1, c.y + 1};
        const int tie =
            side_of_crossing(world(s0, scale_exp), world(s1, scale_exp), world(t0, scale_exp),
                             world(t1, scale_exp), world(ua, scale_exp), world(ub, scale_exp));
        ++ties;
        if (tie != 0) {
            ++wrong;
        }
        // One unit off: the end ub moves by (0, 1), so c leaves the line and the side is nonzero.
        const ipt off{c.x + 1, c.y + 2};
        const int near =
            side_of_crossing(world(s0, scale_exp), world(s1, scale_exp), world(t0, scale_exp),
                             world(t1, scale_exp), world(ua, scale_exp), world(off, scale_exp));
        const int near_want = oracle_side_of_crossing(s0, s1, t0, t1, ua, off);
        ++nudged;
        if (near != near_want || near == 0) {
            ++wrong;
        }
    }
    std::println("crossing_order_test: lado do cruzamento escala 2^{} casos={} empates={} "
                 "quase={} errados={}",
                 scale_exp, cases, ties, nudged, wrong);
    g_cases += static_cast<int>(cases + ties + nudged);
    count_case(cases > 0 && ties > 0 && wrong == 0, "lado do cruzamento: sinais e empates batem");
}

// s is u itself, or t is u: the crossing lies on u, so the answer is 0 and the predicate need not
// be called for it.
void side_of_crossing_on_its_own_segment_is_zero() {
    const ipt a{-2, -2};
    const ipt b{2, 2};
    const ipt c{-2, 2};
    const ipt d{2, -2};
    const int on_s = side_of_crossing(world(a, 0), world(b, 0), world(c, 0), world(d, 0),
                                      world(a, 0), world(b, 0));
    const int on_t = side_of_crossing(world(a, 0), world(b, 0), world(c, 0), world(d, 0),
                                      world(c, 0), world(d, 0));
    count_case(on_s == 0 && on_t == 0, "lado do cruzamento sobre s ou t: sinal 0");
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

// Near-degenerate family: small integer segments moved by a common offset of 2^20. The side is
// invariant under translation, so the oracle runs on the unshifted integers (int64 holds degree 4
// there). After the shift every coordinate is still an exact float and the differences are still
// exact in double, but the permanent of E is about 2^87 while |E| is at most about 2^21, so the
// filter (|E| > 256 u permanent) never vouches for the sign: the exact path must decide every case.
// A filter-only predicate that answers 0 when it does not vouch fails here (the sabotage).
void near_degenerate_family_needs_exact_path() {
    constexpr double offset = 1048576.0; // 2^20
    const auto shifted = [](ipt p) {
        return gltfx_vec2_world{static_cast<double>(p.x) + offset,
                                static_cast<double>(p.y) + offset};
    };
    std::size_t cases = 0;
    std::size_t nonzero = 0;
    std::size_t wrong = 0;
    std::uint32_t state = 4242U;
    const auto next = [&state]() -> std::int64_t {
        state = state * 1664525U + 1013904223U;
        return static_cast<std::int64_t>((state >> 16U) % 41U) - 20;
    };
    for (int trial = 0; trial < 3000; ++trial) {
        const ipt s0{next(), next()};
        const ipt s1{next(), next()};
        const ipt t0{next(), next()};
        const ipt t1{next(), next()};
        const ipt u0{next(), next()};
        const ipt u1{next(), next()};
        if (cross(sub(s1, s0), sub(t1, t0)) == 0 || (u0.x == u1.x && u0.y == u1.y) ||
            (s0.x == s1.x && s0.y == s1.y)) {
            continue;
        }
        const int want = oracle_side_of_crossing(s0, s1, t0, t1, u0, u1);
        const int got = side_of_crossing(shifted(s0), shifted(s1), shifted(t0), shifted(t1),
                                         shifted(u0), shifted(u1));
        ++cases;
        if (want != 0) {
            ++nonzero;
        }
        if (got != want) {
            ++wrong;
        }
    }
    std::println("crossing_order_test: lado quase degenerado deslocado 2^20 casos={} "
                 "nao_nulos={} errados={}",
                 cases, nonzero, wrong);
    g_cases += static_cast<int>(cases);
    count_case(cases > 0 && nonzero > 0 && wrong == 0,
               "lado do cruzamento quase degenerado: conta exata decide e bate com o oraculo");
}

} // namespace

GLINTFX_TEST(crossing_order_test_main) {
    for (int k = -100; k <= 100; k += 50) {
        exhaustive_grid_matches_oracle(k, "pontos");
    }
    heights_match_oracle();
    for (int k = -100; k <= 100; k += 100) {
        side_of_crossing_matches_oracle(k);
    }
    side_of_crossing_on_its_own_segment_is_zero();
    antisymmetry_and_transitivity();
    crossing_on_its_own_point_is_zero();
    near_degenerate_family_needs_exact_path();
    std::println("crossing_order_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}
