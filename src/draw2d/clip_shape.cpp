// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_shape.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

// draw2d/clip_shape.cpp - R2D-CLIP-SHAPE F1, the implementation of the rules stated in
// clip_shape.hpp. Each function does one thing: validation, the CSS fit, the support of one quarter
// arc, the bounds, the distance to one quarter arc, the distance to the boundary, the inside test,
// the coverage and the reduction.

namespace glintfx::draw2d {
namespace {

constexpr double k_half_pi = 1.57079632679489661923;
constexpr double k_two_pi = 6.28318530717958647692;
constexpr int k_bisect_cap = 1100;
constexpr int k_ray_cap = 2000;
constexpr double k_bound_margin = 2.0;
// How far beyond the surface a clamped edge lies: a side that long holds any two radii.
constexpr double k_reach = 2.0 * clip_shape_radius_ceiling + k_bound_margin;
constexpr double k_no_contribution = -std::numeric_limits<double>::infinity();
// Turned reduction is refused above this magnitude (2^21 px). Below it each local coordinate has an
// absolute rounding error under 1e-7 px, against the 2 px margin of the proof at reduce_turned().
constexpr double k_turn_exact_limit = 2097152.0;

// A point or a direction in the plane, in pixels.
struct plane_point {
    double x = 0.0;
    double y = 0.0;
};

// One corner arc in an unrotated frame: its centre, its radii, and the quadrant it turns in. The
// arc is centre + (sign.x rx cos t, sign.y ry sin t) for t in [0, pi/2].
struct arc {
    double cx = 0.0;
    double cy = 0.0;
    clip_shape_radius r{};
    plane_point sign{};
};

using arc_set = std::array<arc, 4>;

// --- Validity ---

bool finite_non_negative(double v) noexcept { return std::isfinite(v) && v >= 0.0; }

bool radius_is_valid(clip_shape_radius r) noexcept {
    return finite_non_negative(r.rx) && finite_non_negative(r.ry);
}

bool corners_are_valid(const clip_shape_corners &c) noexcept {
    return radius_is_valid(c.top_left) && radius_is_valid(c.top_right) &&
           radius_is_valid(c.bottom_right) && radius_is_valid(c.bottom_left);
}

bool same_radius(clip_shape_radius a, clip_shape_radius b) noexcept {
    return a.rx == b.rx && a.ry == b.ry;
}

bool same_corners(const clip_shape_corners &a, const clip_shape_corners &b) noexcept {
    return same_radius(a.top_left, b.top_left) && same_radius(a.top_right, b.top_right) &&
           same_radius(a.bottom_right, b.bottom_right) && same_radius(a.bottom_left, b.bottom_left);
}

// --- CSS fit: a zero axis squares the corner; otherwise every radius scales by the least f. ---

clip_shape_radius square_if_zero_axis(clip_shape_radius r) noexcept {
    if (r.rx == 0.0 || r.ry == 0.0) {
        return clip_shape_radius{};
    }
    return r;
}

void square_zero_corners(clip_shape_corners &c) noexcept {
    c.top_left = square_if_zero_axis(c.top_left);
    c.top_right = square_if_zero_axis(c.top_right);
    c.bottom_right = square_if_zero_axis(c.bottom_right);
    c.bottom_left = square_if_zero_axis(c.bottom_left);
}

double fit_ratio(double f, double side, double sum) noexcept {
    if (sum <= side) {
        return f;
    }
    return std::min(f, side / sum);
}

double css_scale_factor(const clip_shape &s) noexcept {
    const clip_shape_corners &c = s.corners;
    double f = 1.0;
    f = fit_ratio(f, s.w, c.top_left.rx + c.top_right.rx);
    f = fit_ratio(f, s.w, c.bottom_left.rx + c.bottom_right.rx);
    f = fit_ratio(f, s.h, c.top_left.ry + c.bottom_left.ry);
    f = fit_ratio(f, s.h, c.top_right.ry + c.bottom_right.ry);
    return f;
}

clip_shape_radius scaled_radius(clip_shape_radius r, double f) noexcept {
    return clip_shape_radius{.rx = r.rx * f, .ry = r.ry * f};
}

void scale_corners(clip_shape_corners &c, double f) noexcept {
    c.top_left = scaled_radius(c.top_left, f);
    c.top_right = scaled_radius(c.top_right, f);
    c.bottom_right = scaled_radius(c.bottom_right, f);
    c.bottom_left = scaled_radius(c.bottom_left, f);
}

// --- Bounds: the support function of the rounded box, over its four quarter arcs. ---

arc_set unrotated_arcs(const clip_shape &s) noexcept {
    const clip_shape_corners &c = s.corners;
    const double x1 = s.x + s.w;
    const double y1 = s.y + s.h;
    return arc_set{
        arc{s.x + c.top_left.rx, s.y + c.top_left.ry, c.top_left, plane_point{-1.0, -1.0}},
        arc{x1 - c.top_right.rx, s.y + c.top_right.ry, c.top_right, plane_point{1.0, -1.0}},
        arc{x1 - c.bottom_right.rx, y1 - c.bottom_right.ry, c.bottom_right, plane_point{1.0, 1.0}},
        arc{s.x + c.bottom_left.rx, y1 - c.bottom_left.ry, c.bottom_left, plane_point{-1.0, 1.0}},
    };
}

// The largest projection of one quarter arc on dir. Its projection is R cos(t - theta), with
// (cos theta, sin theta) the direction of (sign.x rx dir.x, sign.y ry dir.y): the peak is R when
// theta lies in the quarter turn, and the larger end otherwise.
double quarter_support(const arc &a, plane_point dir) noexcept {
    const double ex = a.sign.x * a.r.rx * dir.x;
    const double ey = a.sign.y * a.r.ry * dir.y;
    double theta = std::atan2(ey, ex);
    if (theta < 0.0) {
        theta += k_two_pi;
    }
    if (theta <= k_half_pi) {
        return std::hypot(ex, ey);
    }
    return std::max(ex, ey);
}

// The support of the rounded box on the unit direction dir, measured from the origin.
double support(const arc_set &arcs, plane_point origin, plane_point dir) noexcept {
    double best = k_no_contribution;
    for (const arc &a : arcs) {
        const double centre = (a.cx - origin.x) * dir.x + (a.cy - origin.y) * dir.y;
        best = std::max(best, centre + quarter_support(a, dir));
    }
    return best;
}

// --- Distance to the boundary (R2D-CLIP-SHAPE F1, round 4). The boundary is eight pieces: four
// straight edges and four quarter arcs. The unsigned distance is the least distance to any of
// them; no corner is chosen by zone. The sign comes from the inside test below, apart from it. ---

// The arc set of a fitted box in its local frame, centred at the origin (not the top-left corner).
arc_set local_arcs(plane_point half, const clip_shape_corners &c) noexcept {
    return arc_set{
        arc{-half.x + c.top_left.rx, -half.y + c.top_left.ry, c.top_left, plane_point{-1.0, -1.0}},
        arc{half.x - c.top_right.rx, -half.y + c.top_right.ry, c.top_right, plane_point{1.0, -1.0}},
        arc{half.x - c.bottom_right.rx, half.y - c.bottom_right.ry, c.bottom_right,
            plane_point{1.0, 1.0}},
        arc{-half.x + c.bottom_left.rx, half.y - c.bottom_left.ry, c.bottom_left,
            plane_point{-1.0, 1.0}},
    };
}

// Distance from p to the segment ab. A zero-length segment is its point a.
double segment_distance(plane_point a, plane_point b, plane_point p) noexcept {
    const double ex = b.x - a.x;
    const double ey = b.y - a.y;
    const double len2 = ex * ex + ey * ey;
    double t = 0.0;
    if (len2 > 0.0) {
        t = std::clamp(((p.x - a.x) * ex + (p.y - a.y) * ey) / len2, 0.0, 1.0);
    }
    return std::hypot(p.x - (a.x + t * ex), p.y - (a.y + t * ey));
}

// Eberly's bisection for the first quadrant, F(t) of the foot of the normal through (u, v).
double ellipse_residual(double e0, double e1, plane_point y, double t) noexcept {
    const double p = e0 * y.x / (t + e0 * e0);
    const double q = e1 * y.y / (t + e1 * e1);
    return p * p + q * q - 1.0;
}

// The unique root of F in (t0, t1], by bisection between the bounds of Eberly, for y0 > 0, y1 > 0.
double ellipse_root(double e0, double e1, plane_point y) noexcept {
    double lo = -e1 * e1 + e1 * y.y;
    double hi = -e1 * e1 + std::sqrt(e0 * e0 * y.x * y.x + e1 * e1 * y.y * y.y);
    for (int i = 0; i < k_bisect_cap; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (mid <= lo || mid >= hi) {
            break;
        }
        if (ellipse_residual(e0, e1, y, mid) > 0.0) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return 0.5 * (lo + hi);
}

// Distance from the first-quadrant point y to the ellipse with e0 >= e1 > 0 (Eberly, cases by zero
// coordinates; the bisection case is the strictly positive one).
double ellipse_first_quadrant_distance(double e0, double e1, plane_point y) noexcept {
    const double e0s = e0 * e0;
    const double e1s = e1 * e1;
    if (y.y > 0.0) {
        if (y.x > 0.0) {
            const double t = ellipse_root(e0, e1, y);
            const double x0 = e0s * y.x / (t + e0s);
            const double x1 = e1s * y.y / (t + e1s);
            return std::hypot(x0 - y.x, x1 - y.y);
        }
        return std::fabs(y.y - e1);
    }
    if (y.x < (e0s - e1s) / e0) {
        const double x0 = e0s * y.x / (e0s - e1s);
        const double x1 = e1 * std::sqrt(1.0 - (x0 / e0) * (x0 / e0));
        return std::hypot(x0 - y.x, x1);
    }
    return std::fabs(y.x - e0);
}

// Distance from a point of the closed first quadrant to the quarter arc of semi-axes (rx, ry). The
// full ellipse's nearest point to such a point lies in the same closed quadrant, so it is on the
// arc.
double ellipse_distance(clip_shape_radius axes, plane_point p) noexcept {
    if (axes.rx >= axes.ry) {
        return ellipse_first_quadrant_distance(axes.rx, axes.ry, p);
    }
    return ellipse_first_quadrant_distance(axes.ry, axes.rx, plane_point{p.y, p.x});
}

// The normal-foot equation of the ellipse of semi-axes (a, b) seen from q. A foot
// n(t) = (a^2 qx / (t + a^2), b^2 qy / (t + b^2)) lies on the ellipse exactly when
// F(t) = (a qx / (t + a^2))^2 + (b qy / (t + b^2))^2 - 1 = 0. F is convex between its poles
// -a^2 and -b^2, and tends to -1 at both infinite ends, so each piece holds a known number of
// roots.
struct normal_equation {
    double a2 = 0.0;  // a^2
    double b2 = 0.0;  // b^2
    double ax2 = 0.0; // (a qx)^2
    double by2 = 0.0; // (b qy)^2
};

double normal_residual(const normal_equation &e, double t) noexcept {
    const double da = t + e.a2;
    const double db = t + e.b2;
    return e.ax2 / (da * da) + e.by2 / (db * db) - 1.0;
}

double normal_residual_slope(const normal_equation &e, double t) noexcept {
    const double da = t + e.a2;
    const double db = t + e.b2;
    return -2.0 * e.ax2 / (da * da * da) - 2.0 * e.by2 / (db * db * db);
}

// The crossing of g in (lo, hi): g(lo) has the sign flagged by lo_negative and the other end the
// opposite one. The bisection never evaluates an end, so a pole at an end is never touched.
template <class Fn> double crossing(Fn g, double lo, double hi, bool lo_negative) noexcept {
    for (int i = 0; i < k_bisect_cap; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (mid <= lo || mid >= hi) {
            break;
        }
        if ((g(mid) < 0.0) == lo_negative) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return 0.5 * (lo + hi);
}

// The roots of F, at most four: one on (-inf, lo), one on (hi, +inf), and at most two between the
// poles lo <= hi, where F is convex and dips to its minimum (the argmin of F is the zero of F').
struct roots {
    std::array<double, 4> t{};
    int count = 0;
    void add(double v) noexcept {
        if (count < 4) {
            t[static_cast<std::size_t>(count++)] = v;
        }
    }
};

roots normal_roots(const normal_equation &e) noexcept {
    const double lo = -std::max(e.a2, e.b2);
    const double hi = -std::min(e.a2, e.b2);
    const auto f = [&e](double s) { return normal_residual(e, s); };
    roots out;
    // (-inf, lo): F rises from -1 to +inf, monotone. Bracket the left end by doubling the distance.
    double left = lo - 1.0;
    for (int i = 0; i < k_ray_cap && f(left) >= 0.0; ++i) {
        left = lo - 2.0 * (lo - left);
    }
    out.add(crossing(f, left, lo, true));
    // (hi, +inf): F falls from +inf to -1, monotone.
    double right = hi + 1.0;
    for (int i = 0; i < k_ray_cap && f(right) >= 0.0; ++i) {
        right = hi + 2.0 * (right - hi);
    }
    out.add(crossing(f, hi, right, false));
    if (hi > lo) {
        const auto slope = [&e](double s) { return normal_residual_slope(e, s); };
        const double vertex = crossing(slope, lo, hi, true);
        if (f(vertex) < 0.0) {
            out.add(crossing(f, lo, vertex, false));
            out.add(crossing(f, vertex, hi, true));
        }
    }
    return out;
}

// Feet of the normals from q on the full ellipse; the caller keeps the ones in the first quadrant.
struct feet {
    std::array<plane_point, 4> p{};
    int count = 0;
    void add(plane_point v) noexcept {
        if (count < 4) {
            p[static_cast<std::size_t>(count++)] = v;
        }
    }
};

feet normal_feet(clip_shape_radius r, plane_point q) noexcept {
    feet out;
    const double a2 = r.rx * r.rx;
    const double b2 = r.ry * r.ry;
    // The normal from an axis point has a foot off the axis only at the multiplier t = -a^2 (or
    // -b^2), where the parametrisation above has a 0/0: those feet are solved in closed form.
    if (q.x == 0.0) {
        if (q.y != 0.0 && a2 != b2) {
            const double ny = q.y * b2 / (b2 - a2);
            if (std::fabs(ny) <= r.ry) {
                out.add(plane_point{r.rx * std::sqrt(1.0 - (ny / r.ry) * (ny / r.ry)), ny});
            }
        }
        return out;
    }
    if (q.y == 0.0) {
        if (a2 != b2) {
            const double nx = q.x * a2 / (a2 - b2);
            if (std::fabs(nx) <= r.rx) {
                out.add(plane_point{nx, r.ry * std::sqrt(1.0 - (nx / r.rx) * (nx / r.rx))});
            }
        }
        return out;
    }
    const normal_equation e{
        .a2 = a2, .b2 = b2, .ax2 = (r.rx * q.x) * (r.rx * q.x), .by2 = (r.ry * q.y) * (r.ry * q.y)};
    const roots rt = normal_roots(e);
    for (int i = 0; i < rt.count; ++i) {
        const double t = rt.t[static_cast<std::size_t>(i)];
        out.add(plane_point{a2 * q.x / (t + a2), b2 * q.y / (t + b2)});
    }
    return out;
}

// The distance from q to the quarter arc of semi-axes (rx, ry) in its own first quadrant, for q
// with any signs. In the closed first quadrant the nearest point of the full ellipse is on the arc:
// Eberly's bisection answers. Elsewhere the nearest point of the arc is an endpoint or a foot of a
// normal in the first quadrant, so the minimum over those candidates is the answer (each candidate
// lies on the arc, so none can undercut the minimum).
double quarter_arc_distance(clip_shape_radius r, plane_point q) noexcept {
    // A coordinate at round-off level of the arc is an axis coordinate: a pixel centre on the axis
    // of a corner comes out as -3e-15 rather than 0, and the sign would route it to the normal-foot
    // roots, which lose all precision for a vanishing coordinate. Eberly's axis branch is exact.
    const double snap = 1e-12 * std::max(r.rx, r.ry);
    if (std::fabs(q.x) <= snap) {
        q.x = 0.0;
    }
    if (std::fabs(q.y) <= snap) {
        q.y = 0.0;
    }
    if (q.x >= 0.0 && q.y >= 0.0) {
        return ellipse_distance(r, q);
    }
    double best = std::min(std::hypot(q.x - r.rx, q.y), std::hypot(q.x, q.y - r.ry));
    const feet candidates = normal_feet(r, q);
    for (int i = 0; i < candidates.count; ++i) {
        const plane_point n = candidates.p[static_cast<std::size_t>(i)];
        if (n.x >= 0.0 && n.y >= 0.0) {
            best = std::min(best, std::hypot(q.x - n.x, q.y - n.y));
        }
    }
    return best;
}

// A lower bound of the distance from u to the quarter box [0, rx] x [0, ry] that holds the arc.
double quarter_box_distance(clip_shape_radius r, plane_point u) noexcept {
    const double dx = std::max({0.0, -u.x, u.x - r.rx});
    const double dy = std::max({0.0, -u.y, u.y - r.ry});
    return std::hypot(dx, dy);
}

// The unsigned distance from the local point to the boundary: the least of the four edges and of
// the four arcs. An arc whose box is no nearer than the best so far cannot change the minimum.
double boundary_distance(plane_point half, const clip_shape_corners &c, plane_point q) noexcept {
    double best = std::min({segment_distance(plane_point{-half.x + c.top_left.rx, -half.y},
                                             plane_point{half.x - c.top_right.rx, -half.y}, q),
                            segment_distance(plane_point{half.x, -half.y + c.top_right.ry},
                                             plane_point{half.x, half.y - c.bottom_right.ry}, q),
                            segment_distance(plane_point{half.x - c.bottom_right.rx, half.y},
                                             plane_point{-half.x + c.bottom_left.rx, half.y}, q),
                            segment_distance(plane_point{-half.x, half.y - c.bottom_left.ry},
                                             plane_point{-half.x, -half.y + c.top_left.ry}, q)});
    for (const arc &a : local_arcs(half, c)) {
        if (!(a.r.rx > 0.0 && a.r.ry > 0.0)) {
            continue;
        }
        const plane_point u{a.sign.x * (q.x - a.cx), a.sign.y * (q.y - a.cy)};
        if (quarter_box_distance(a.r, u) >= best) {
            continue;
        }
        best = std::min(best, quarter_arc_distance(a.r, u));
    }
    return best;
}

// Inside the shape: in the sharp box, and, in each corner box, within the ellipse of that corner.
// Every corner is tested: corner boxes of the fitted shape may overlap, so the first match is not
// enough.
bool inside_shape(plane_point half, const clip_shape_corners &c, plane_point q) noexcept {
    if (std::fabs(q.x) > half.x || std::fabs(q.y) > half.y) {
        return false;
    }
    for (const arc &a : local_arcs(half, c)) {
        if (!(a.r.rx > 0.0 && a.r.ry > 0.0)) {
            continue;
        }
        const double dx = q.x - a.cx;
        const double dy = q.y - a.cy;
        const bool in_corner_box = a.sign.x * dx > 0.0 && a.sign.y * dy > 0.0;
        if (in_corner_box && (dx / a.r.rx) * (dx / a.r.rx) + (dy / a.r.ry) * (dy / a.r.ry) > 1.0) {
            return false;
        }
    }
    return true;
}

// Signed distance of the local point to the rounded box of half sides half: the unsigned distance
// to the boundary, negative inside.
double rounded_box_distance(plane_point half, const clip_shape_corners &c,
                            plane_point local) noexcept {
    if (std::isnan(local.x) || std::isnan(local.y)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const double d = boundary_distance(half, c, local);
    return inside_shape(half, c, local) ? -d : d;
}

// --- Reduction: clamp the edges that lie beyond the bound, keep every visible edge where it is.
// ---

bool radii_within(const clip_shape_corners &c, double bound) noexcept {
    const std::array<clip_shape_radius, 4> all{c.top_left, c.top_right, c.bottom_right,
                                               c.bottom_left};
    return std::all_of(all.begin(), all.end(),
                       [bound](clip_shape_radius r) { return r.rx <= bound && r.ry <= bound; });
}

// Clamps one axis: the start and the far end go to [lo, hi]. The length is recomputed only when a
// clamp moved an end, so an untouched axis keeps its exact double values.
void clamp_axis(double &start, double &length, double lo, double hi) noexcept {
    const double end = start + length;
    if (start >= lo && end <= hi) {
        return;
    }
    const double new_start = std::clamp(start, lo, hi);
    const double new_end = std::clamp(end, lo, hi);
    start = new_start;
    length = new_end - new_start;
}

// --- Turned reduction (F1b). The shape's own frame: centre and turn, in the convention of
// clip_shape_signed_distance, so that a point is local = (dx cos + dy sin, -dx sin + dy cos). ---

struct local_frame {
    plane_point centre{};
    double cosine = 1.0;
    double sine = 0.0;
};

local_frame frame_of(const clip_shape &s) noexcept {
    return local_frame{.centre = plane_point{s.x + s.w * 0.5, s.y + s.h * 0.5},
                       .cosine = std::cos(s.turn_radians),
                       .sine = std::sin(s.turn_radians)};
}

plane_point to_local(const local_frame &f, plane_point p) noexcept {
    const double dx = p.x - f.centre.x;
    const double dy = p.y - f.centre.y;
    return plane_point{dx * f.cosine + dy * f.sine, -dx * f.sine + dy * f.cosine};
}

plane_point from_local(const local_frame &f, plane_point l) noexcept {
    return plane_point{f.centre.x + l.x * f.cosine - l.y * f.sine,
                       f.centre.y + l.x * f.sine + l.y * f.cosine};
}

// The least and greatest local coordinates of the four corners of the surface.
struct local_box {
    double u0 = 0.0;
    double u1 = 0.0;
    double v0 = 0.0;
    double v1 = 0.0;
};

local_box surface_local_box(const local_frame &f, double w, double h) noexcept {
    const std::array<plane_point, 4> corners{plane_point{0.0, 0.0}, plane_point{w, 0.0},
                                             plane_point{0.0, h}, plane_point{w, h}};
    local_box b{.u0 = std::numeric_limits<double>::infinity(),
                .u1 = -std::numeric_limits<double>::infinity(),
                .v0 = std::numeric_limits<double>::infinity(),
                .v1 = -std::numeric_limits<double>::infinity()};
    for (const plane_point p : corners) {
        const plane_point l = to_local(f, p);
        b.u0 = std::min(b.u0, l.x);
        b.u1 = std::max(b.u1, l.x);
        b.v0 = std::min(b.v0, l.y);
        b.v1 = std::max(b.v1, l.y);
    }
    return b;
}

// True when every magnitude that enters the local frame is within k_turn_exact_limit.
bool turned_frame_is_exact(const clip_shape &s, double w, double h) noexcept {
    const double mag = std::max({std::fabs(s.x), std::fabs(s.y), s.w, s.h, w, h});
    return mag <= k_turn_exact_limit;
}

// A shape that reaches no surface pixel: no area, placed beyond the surface.
void make_invisible(clip_shape &shape) noexcept {
    shape = clip_shape{.x = -k_reach, .y = -k_reach, .edge = shape.edge};
}

// True when [start, start + length] lies wholly outside [lo, hi], the surface grown by the margin.
bool misses(double start, double length, double lo, double hi) noexcept {
    return start > hi + k_bound_margin || start + length < lo - k_bound_margin;
}

// Turned reduction. PROOF, for a shape whose radii are at most the ceiling (checked by the caller),
// whose magnitudes pass turned_frame_is_exact, and which reaches the local box of the surface
// corners, [u0, u1] x [v0, v1]:
//  (1) every surface pixel centre has local coordinates inside that box;
//  (2) an end that is clamped lies reach = 2 ceiling + 2 beyond it. Its corner arcs span at most
//      the ceiling along the axis, so before and after the clamp every arc of that end lies at
//      least 2 px beyond the surface box;
//  (3) hence every boundary element that moves, and every element that replaces it, is at least
//      2 px from every surface pixel centre, where coverage is 0 or 1 on both shapes;
//  (4) a clamped side is at least 2 ceiling long, so the two radii on it still fit and CSS scales
//      nothing.
// Clamping uses clamp_axis, so an axis inside the bounds keeps its exact values. When nothing
// moved, the shape is left untouched.
void reduce_turned(clip_shape &shape, double surface_w, double surface_h) noexcept {
    const local_frame f = frame_of(shape);
    const local_box s = surface_local_box(f, surface_w, surface_h);
    const double half_w = shape.w * 0.5;
    const double half_h = shape.h * 0.5;
    double u0 = -half_w;
    double uw = shape.w;
    double v0 = -half_h;
    double vh = shape.h;
    if (misses(u0, uw, s.u0, s.u1) || misses(v0, vh, s.v0, s.v1)) {
        make_invisible(shape);
        return;
    }
    clamp_axis(u0, uw, s.u0 - k_reach, s.u1 + k_reach);
    clamp_axis(v0, vh, s.v0 - k_reach, s.v1 + k_reach);
    if (u0 == -half_w && uw == shape.w && v0 == -half_h && vh == shape.h) {
        return;
    }
    const plane_point centre = from_local(f, plane_point{u0 + uw * 0.5, v0 + vh * 0.5});
    shape.x = centre.x - uw * 0.5;
    shape.y = centre.y - vh * 0.5;
    shape.w = uw;
    shape.h = vh;
}

// The axis-aligned reduction: the same proof, with the surface itself as the local box.
void reduce_aligned(clip_shape &shape, double surface_w, double surface_h) noexcept {
    if (misses(shape.x, shape.w, 0.0, surface_w) || misses(shape.y, shape.h, 0.0, surface_h)) {
        make_invisible(shape);
        return;
    }
    clamp_axis(shape.x, shape.w, -k_reach, surface_w + k_reach);
    clamp_axis(shape.y, shape.h, -k_reach, surface_h + k_reach);
}

} // namespace

bool clip_shape_is_valid(const clip_shape &shape) noexcept {
    return std::isfinite(shape.x) && std::isfinite(shape.y) && finite_non_negative(shape.w) &&
           finite_non_negative(shape.h) && std::isfinite(shape.turn_radians) &&
           corners_are_valid(shape.corners);
}

clip_shape clip_shape_fitted(const clip_shape &shape) noexcept {
    clip_shape fitted = shape;
    square_zero_corners(fitted.corners);
    scale_corners(fitted.corners, css_scale_factor(fitted));
    return fitted;
}

clip_shape_extent clip_shape_bounds(const clip_shape &fitted) noexcept {
    const arc_set arcs = unrotated_arcs(fitted);
    const plane_point origin{fitted.x + fitted.w * 0.5, fitted.y + fitted.h * 0.5};
    const double cosine = std::cos(fitted.turn_radians);
    const double sine = std::sin(fitted.turn_radians);
    const double grow = fitted.edge == clip_shape_edge::smooth ? 0.5 : 0.0;
    // World axes in the local frame: x is (cos, -sin), y is (sin, cos), as gltfx_transform turns.
    const double right = support(arcs, origin, plane_point{cosine, -sine});
    const double left = support(arcs, origin, plane_point{-cosine, sine});
    const double down = support(arcs, origin, plane_point{sine, cosine});
    const double up = support(arcs, origin, plane_point{-sine, -cosine});
    return clip_shape_extent{.x0 = origin.x - left - grow,
                             .y0 = origin.y - up - grow,
                             .x1 = origin.x + right + grow,
                             .y1 = origin.y + down + grow};
}

double clip_shape_signed_distance(const clip_shape &fitted, double px, double py) noexcept {
    const plane_point half{fitted.w * 0.5, fitted.h * 0.5};
    const double dx = px - (fitted.x + half.x);
    const double dy = py - (fitted.y + half.y);
    const double cosine = std::cos(fitted.turn_radians);
    const double sine = std::sin(fitted.turn_radians);
    const plane_point local{dx * cosine + dy * sine, -dx * sine + dy * cosine};
    return rounded_box_distance(half, fitted.corners, local);
}

float clip_shape_coverage(const clip_shape &fitted, double px, double py) noexcept {
    const double d = clip_shape_signed_distance(fitted, px, py);
    if (std::isnan(d)) {
        return 0.0F;
    }
    if (fitted.edge == clip_shape_edge::hard) {
        return d <= 0.0 ? 1.0F : 0.0F;
    }
    return static_cast<float>(std::clamp(0.5 - d, 0.0, 1.0));
}

bool clip_shape_reduce_for_surface(clip_shape &shape, double surface_w, double surface_h) noexcept {
    if (!radii_within(shape.corners, clip_shape_radius_ceiling)) {
        return false;
    }
    if (shape.turn_radians == 0.0) {
        reduce_aligned(shape, surface_w, surface_h);
        return true;
    }
    if (!turned_frame_is_exact(shape, surface_w, surface_h)) {
        return false;
    }
    reduce_turned(shape, surface_w, surface_h);
    return true;
}

} // namespace glintfx::draw2d
