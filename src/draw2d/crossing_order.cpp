// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/crossing_order.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

#include "draw2d/wide_int.hpp"

// draw2d/crossing_order.cpp - R2D-FILL-POLYGON, P4 (D-WP1-0283). Two layers, in this order:
//
// 1. THE FILTER. Every expression is evaluated in double together with its PERMANENT: the same tree
//    with every operation's operands taken in absolute value (fv below). The rounding error of the
//    evaluated value is at most gamma_M times the permanent, with M the number of operations on any
//    path (Higham, Accuracy and Stability of Numerical Algorithms, sec. 3.1). M is below 128 for
//    every expression here, and the certificate uses 256 u (u = 2^-53): |value| > 256 u permanent
//    vouches for the sign. Inputs outside the float range are not filtered (the window below).
// 2. THE EXACT COMPUTATION, when the filter does not vouch: every double is a whole number over a
//    common unit (the smallest unit of the call), and the expressions are evaluated in wide_int
//    integers. Homogeneity makes the common scale harmless: every comparison sides with the same
//    total degree, so the sign does not depend on the unit.
//
// THE COMPARISONS. The crossing of a-b and c-d is (X/D, Y/D) with D = cross(b-a, d-c),
// N = cross(c-a, d-c), X = a.x D + (b.x-a.x) N, Y = a.y D + (b.y-a.y) N: numerators of degree 3
// over a denominator of degree 2. Comparing two crossings is degree 5, comparing one with a stored
// point is degree 3, and an edge's height at an abscissa is degree 2 over degree 1.
namespace glintfx::draw2d {

namespace {

using glintfx::gltfx_vec2_world;
using wide_int::whole;

// The certificate: |value| > k_filter_factor * permanent vouches for the sign (256 u, u = 2^-53).
constexpr double k_filter_factor = 256.0 * 0x1p-53;

// The window of the filter: a float-range coordinate (or zero). Outside it the exact path decides.
constexpr double k_window_low = 0x1p-150;
constexpr double k_window_high = 0x1p130;

// A double with its permanent.
struct fv {
    double v;
    double p;
};

fv lift(double d) noexcept { return fv{d, std::fabs(d)}; }
fv sub(fv a, fv b) noexcept { return fv{a.v - b.v, a.p + b.p}; }
fv add(fv a, fv b) noexcept { return fv{a.v + b.v, a.p + b.p}; }
fv mul(fv a, fv b) noexcept { return fv{a.v * b.v, a.p * b.p}; }

// The sign of e when the filter vouches for it; nothing otherwise (zero is never vouched for).
std::optional<int> certified_sign(fv e) noexcept {
    if (std::fabs(e.v) > k_filter_factor * e.p) {
        return e.v > 0.0 ? 1 : -1;
    }
    return std::nullopt;
}

bool in_window(double d) noexcept {
    const double m = std::fabs(d);
    return m == 0.0 || (m >= k_window_low && m <= k_window_high);
}

template <std::size_t N> bool all_in_window(const std::array<double, N> &values) noexcept {
    for (const double value : values) {
        if (!in_window(value)) {
            return false;
        }
    }
    return true;
}

// The smallest unit exponent of the nonzero values: every value is a whole number over 2^base.
template <std::size_t N> int common_base(const std::array<double, N> &values) noexcept {
    int base = 0;
    bool any = false;
    for (const double value : values) {
        if (value == 0.0) {
            continue;
        }
        const int unit = wide_int::unit_exponent(value);
        base = any ? std::min(base, unit) : unit;
        any = true;
    }
    return base;
}

// ---- filter -------------------------------------------------------------------------------

struct fpt {
    fv x;
    fv y;
};

fpt flift(gltfx_vec2_world p) noexcept { return fpt{lift(p.x), lift(p.y)}; }

// The crossing of a-b and c-d, in the filter's arithmetic: X/D and Y/D, with D's certified sign.
struct fcross {
    fv X;
    fv Y;
    fv D;
};

fcross fcrossing(fpt a, fpt b, fpt c, fpt d) noexcept {
    const fv ux = sub(b.x, a.x);
    const fv uy = sub(b.y, a.y);
    const fv vx = sub(d.x, c.x);
    const fv vy = sub(d.y, c.y);
    const fv wx = sub(c.x, a.x);
    const fv wy = sub(c.y, a.y);
    const fv D = sub(mul(ux, vy), mul(uy, vx));
    const fv N = sub(mul(wx, vy), mul(wy, vx));
    return fcross{add(mul(a.x, D), mul(ux, N)), add(mul(a.y, D), mul(uy, N)), D};
}

// Sign of (p - q) in point_before order, when the filter vouches for the x coordinate.
std::optional<int> filter_compare_points(const fcross &p, const fcross &q) noexcept {
    const std::optional<int> sp = certified_sign(p.D);
    const std::optional<int> sq = certified_sign(q.D);
    if (!sp || !sq) {
        return std::nullopt;
    }
    const std::optional<int> by_x = certified_sign(sub(mul(p.X, q.D), mul(q.X, p.D)));
    if (!by_x) {
        return std::nullopt;
    }
    return *by_x * *sp * *sq;
}

// ---- exact --------------------------------------------------------------------------------

struct wpt {
    whole x;
    whole y;
};

wpt wp(gltfx_vec2_world p, int base) noexcept {
    return wpt{wide_int::whole_of(p.x, base), wide_int::whole_of(p.y, base)};
}

whole wsub(const whole &a, const whole &b) noexcept {
    return wide_int::add(a, wide_int::negated(b));
}

whole wmul(const whole &a, const whole &b) noexcept { return wide_int::multiply(a, b); }

whole wadd(const whole &a, const whole &b) noexcept { return wide_int::add(a, b); }

struct wcross {
    whole X;
    whole Y;
    whole D;
};

wcross wcrossing(const wpt &a, const wpt &b, const wpt &c, const wpt &d) noexcept {
    const whole ux = wsub(b.x, a.x);
    const whole uy = wsub(b.y, a.y);
    const whole vx = wsub(d.x, c.x);
    const whole vy = wsub(d.y, c.y);
    const whole wx = wsub(c.x, a.x);
    const whole wy = wsub(c.y, a.y);
    const whole D = wsub(wmul(ux, vy), wmul(uy, vx));
    const whole N = wsub(wmul(wx, vy), wmul(wy, vx));
    return wcross{wadd(wmul(a.x, D), wmul(ux, N)), wadd(wmul(a.y, D), wmul(uy, N)), D};
}

int exact_compare_points(const wcross &p, const wcross &q) noexcept {
    const int sign_den = wide_int::sign_of(p.D) * wide_int::sign_of(q.D);
    const int by_x = wide_int::sign_of(wsub(wmul(p.X, q.D), wmul(q.X, p.D))) * sign_den;
    if (by_x != 0) {
        return by_x;
    }
    return wide_int::sign_of(wsub(wmul(p.Y, q.D), wmul(q.Y, p.D))) * sign_den;
}

} // namespace

int compare_crossing_points(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world c,
                            gltfx_vec2_world d, gltfx_vec2_world e, gltfx_vec2_world f,
                            gltfx_vec2_world g, gltfx_vec2_world h) noexcept {
    const std::array<double, 16> values{a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y,
                                        e.x, e.y, f.x, f.y, g.x, g.y, h.x, h.y};
    if (all_in_window(values)) {
        const std::optional<int> sign =
            filter_compare_points(fcrossing(flift(a), flift(b), flift(c), flift(d)),
                                  fcrossing(flift(e), flift(f), flift(g), flift(h)));
        if (sign) {
            return *sign;
        }
    }
    const int base = common_base(values);
    return exact_compare_points(wcrossing(wp(a, base), wp(b, base), wp(c, base), wp(d, base)),
                                wcrossing(wp(e, base), wp(f, base), wp(g, base), wp(h, base)));
}

int compare_crossing_to_point(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world c,
                              gltfx_vec2_world d, gltfx_vec2_world p) noexcept {
    const std::array<double, 10> values{a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y, p.x, p.y};
    if (all_in_window(values)) {
        const fcross x = fcrossing(flift(a), flift(b), flift(c), flift(d));
        const std::optional<int> sd = certified_sign(x.D);
        const fpt q = flift(p);
        const std::optional<int> bx = certified_sign(sub(x.X, mul(q.x, x.D)));
        if (sd && bx) {
            return *bx * *sd;
        }
    }
    const int base = common_base(values);
    const wcross x = wcrossing(wp(a, base), wp(b, base), wp(c, base), wp(d, base));
    const wpt wq = wp(p, base);
    const int sd = wide_int::sign_of(x.D);
    const int by_x = wide_int::sign_of(wsub(x.X, wmul(wq.x, x.D))) * sd;
    if (by_x != 0) {
        return by_x;
    }
    return wide_int::sign_of(wsub(x.Y, wmul(wq.y, x.D))) * sd;
}

int compare_edges_at_x(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world c,
                       gltfx_vec2_world d, gltfx_vec2_world p) noexcept {
    const std::array<double, 10> values{a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y, p.x, p.y};
    if (all_in_window(values)) {
        const fpt fa = flift(a);
        const fpt fb = flift(b);
        const fpt fc = flift(c);
        const fpt fd = flift(d);
        const fv e1 = sub(fb.x, fa.x);
        const fv e2 = sub(fd.x, fc.x);
        const fv n1 = add(mul(fa.y, e1), mul(sub(fb.y, fa.y), sub(lift(p.x), fa.x)));
        const fv n2 = add(mul(fc.y, e2), mul(sub(fd.y, fc.y), sub(lift(p.x), fc.x)));
        const std::optional<int> s1 = certified_sign(e1);
        const std::optional<int> s2 = certified_sign(e2);
        const std::optional<int> by_y = certified_sign(sub(mul(n1, e2), mul(n2, e1)));
        if (s1 && s2 && by_y) {
            return *by_y * *s1 * *s2;
        }
    }
    const int base = common_base(values);
    const wpt wa = wp(a, base);
    const wpt wb = wp(b, base);
    const wpt wc = wp(c, base);
    const wpt wd = wp(d, base);
    const whole px = wide_int::whole_of(p.x, base);
    const whole e1 = wsub(wb.x, wa.x);
    const whole e2 = wsub(wd.x, wc.x);
    const whole n1 = wadd(wmul(wa.y, e1), wmul(wsub(wb.y, wa.y), wsub(px, wa.x)));
    const whole n2 = wadd(wmul(wc.y, e2), wmul(wsub(wd.y, wc.y), wsub(px, wc.x)));
    return wide_int::sign_of(wsub(wmul(n1, e2), wmul(n2, e1))) * wide_int::sign_of(e1) *
           wide_int::sign_of(e2);
}

} // namespace glintfx::draw2d
