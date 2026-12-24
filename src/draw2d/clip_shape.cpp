// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_shape.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

// draw2d/clip_shape.cpp - R2D-CLIP-SHAPE F1, the implementation of the rules stated in
// clip_shape.hpp. Each function does one thing: validation, the CSS fit, the support of one quarter
// arc, the bounds, the ellipse distance by bisection, the corner contribution, the rounded-box
// distance, the coverage and the reduction.

namespace glintfx::draw2d {
namespace {

constexpr double k_half_pi = 1.57079632679489661923;
constexpr double k_two_pi = 6.28318530717958647692;
constexpr int k_bisect_cap = 1100;
constexpr double k_bound_margin = 2.0;
constexpr double k_no_contribution = -std::numeric_limits<double>::infinity();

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

// --- Distance: the sharp box, and the ellipse of one corner by bisection (Eberly). ---

// Distance of the quadrant point q to the sharp box with half sides half. Positive outside.
double box_distance(plane_point half, plane_point q) noexcept {
    const double ex = q.x - half.x;
    const double ey = q.y - half.y;
    const double outside = std::hypot(std::max(ex, 0.0), std::max(ey, 0.0));
    const double inside = std::min(std::max(ex, ey), 0.0);
    return outside + inside;
}

// F(t) of Eberly for the first quadrant, with e0 >= e1 > 0: decreasing on t > -e1^2.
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

// Unsigned distance from the first-quadrant point (u, v) to the ellipse of radii axes: the longer
// semi-axis is put first, which the distance does not depend on.
double ellipse_distance(clip_shape_radius axes, plane_point p) noexcept {
    if (axes.rx >= axes.ry) {
        return ellipse_first_quadrant_distance(axes.rx, axes.ry, p);
    }
    return ellipse_first_quadrant_distance(axes.ry, axes.rx, plane_point{p.y, p.x});
}

// Signed: negative inside the ellipse of the given radii centred at the origin, where p is
// measured.
double ellipse_corner_distance(clip_shape_radius axes, plane_point p) noexcept {
    const double k = (p.x / axes.rx) * (p.x / axes.rx) + (p.y / axes.ry) * (p.y / axes.ry);
    const double d = ellipse_distance(axes, p);
    return k < 1.0 ? -d : d;
}

// The contribution of one corner to the signed distance of the local point. The corner owns the
// zone beyond its centre on both axes, where sign selects the side of the corner (-1 or +1 per
// axis); the zone is decided by the corner's own centre, so a radius that passes the centre line
// still owns the points on the far side. Outside the zone the corner adds no constraint.
double corner_contribution(clip_shape_radius r, plane_point half, plane_point sign,
                           plane_point local) noexcept {
    if (!(r.rx > 0.0 && r.ry > 0.0)) {
        return k_no_contribution;
    }
    const double u = sign.x * local.x - (half.x - r.rx);
    const double v = sign.y * local.y - (half.y - r.ry);
    if (!(u > 0.0 && v > 0.0)) {
        return k_no_contribution;
    }
    return ellipse_corner_distance(r, plane_point{u, v});
}

// Signed distance of the local point to the rounded box of half sides half. The shape is the
// intersection of the sharp box and the four corner exclusions, so the distance is the maximum of
// their signed distances: the box, and each corner that owns the point.
double rounded_box_distance(plane_point half, const clip_shape_corners &c,
                            plane_point local) noexcept {
    if (std::isnan(local.x) || std::isnan(local.y)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    constexpr plane_point top_left_sign{-1.0, -1.0};
    constexpr plane_point top_right_sign{1.0, -1.0};
    constexpr plane_point bottom_right_sign{1.0, 1.0};
    constexpr plane_point bottom_left_sign{-1.0, 1.0};
    const plane_point magnitude{std::fabs(local.x), std::fabs(local.y)};
    double d = box_distance(half, magnitude);
    d = std::max(d, corner_contribution(c.top_left, half, top_left_sign, local));
    d = std::max(d, corner_contribution(c.top_right, half, top_right_sign, local));
    d = std::max(d, corner_contribution(c.bottom_right, half, bottom_right_sign, local));
    d = std::max(d, corner_contribution(c.bottom_left, half, bottom_left_sign, local));
    return d;
}

// --- Reduction: clamp the edges that lie beyond the bound, keep every visible edge where it is.
// ---

bool radii_within(const clip_shape_corners &c, double bound) noexcept {
    const std::array<clip_shape_radius, 4> all{c.top_left, c.top_right, c.bottom_right,
                                               c.bottom_left};
    return std::all_of(all.begin(), all.end(),
                       [bound](clip_shape_radius r) { return r.rx <= bound && r.ry <= bound; });
}

bool box_within(const clip_shape &s, const clip_shape_extent &box) noexcept {
    return s.x >= box.x0 && s.x + s.w <= box.x1 && s.y >= box.y0 && s.y + s.h <= box.y1;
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
    const double bound = std::max(surface_w, surface_h) + k_bound_margin;
    const clip_shape_extent box{
        .x0 = -bound, .y0 = -bound, .x1 = surface_w + bound, .y1 = surface_h + bound};
    if (!radii_within(shape.corners, bound)) {
        return false;
    }
    if (shape.turn_radians != 0.0) {
        return box_within(shape, box);
    }
    clip_shape reduced = shape;
    clamp_axis(reduced.x, reduced.w, box.x0, box.x1);
    clamp_axis(reduced.y, reduced.h, box.y0, box.y1);
    if (reduced.w == 0.0 || reduced.h == 0.0) {
        reduced.corners = clip_shape_corners{};
        shape = reduced;
        return true;
    }
    if (!same_corners(clip_shape_fitted(reduced).corners, reduced.corners)) {
        return false;
    }
    shape = reduced;
    return true;
}

} // namespace glintfx::draw2d
