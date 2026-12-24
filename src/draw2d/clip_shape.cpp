// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_shape.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

// draw2d/clip_shape.cpp - R2D-CLIP-SHAPE F1, the implementation of the rules stated in
// clip_shape.hpp. Each function does one thing: validation, the CSS fit, the support function for
// the bounds, the quarter-arc distance, the rounded-box distance, the coverage and the reduction.

namespace glintfx::draw2d {
namespace {

constexpr double k_half_pi = 1.57079632679489661923;
constexpr int k_newton_steps = 16;
constexpr double k_bound_margin = 2.0;

// One corner arc in an unrotated frame: its centre and its radii.
struct arc {
    double cx = 0.0;
    double cy = 0.0;
    clip_shape_radius r{};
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

// --- Bounds: the support function of the rounded box, over the four unrotated arcs. ---

arc_set unrotated_arcs(const clip_shape &s) noexcept {
    const clip_shape_corners &c = s.corners;
    const double x1 = s.x + s.w;
    const double y1 = s.y + s.h;
    return arc_set{
        arc{s.x + c.top_left.rx, s.y + c.top_left.ry, c.top_left},
        arc{x1 - c.top_right.rx, s.y + c.top_right.ry, c.top_right},
        arc{x1 - c.bottom_right.rx, y1 - c.bottom_right.ry, c.bottom_right},
        arc{s.x + c.bottom_left.rx, y1 - c.bottom_left.ry, c.bottom_left},
    };
}

// The largest projection of the rounded box on the unit direction (dx, dy), measured from the
// origin (ox, oy). An ellipse of semi-axes (rx, ry) projects to hypot(rx dx, ry dy) about its
// centre.
double support(const arc_set &arcs, double ox, double oy, double dx, double dy) noexcept {
    double best = -std::numeric_limits<double>::infinity();
    for (const arc &a : arcs) {
        const double centre = (a.cx - ox) * dx + (a.cy - oy) * dy;
        best = std::max(best, centre + std::hypot(a.r.rx * dx, a.r.ry * dy));
    }
    return best;
}

// --- Distance: centred frame, the rounded box, and the quarter arc by Newton. ---

clip_shape_radius quadrant_radius(const clip_shape_corners &c, bool right, bool bottom) noexcept {
    if (right) {
        return bottom ? c.bottom_right : c.top_right;
    }
    return bottom ? c.bottom_left : c.top_left;
}

// Distance of the quadrant point (qx, qy) to the sharp box with half sides hw, hh. Positive
// outside.
double box_distance(double hw, double hh, double qx, double qy) noexcept {
    const double ex = qx - hw;
    const double ey = qy - hh;
    const double outside = std::hypot(std::max(ex, 0.0), std::max(ey, 0.0));
    const double inside = std::min(std::max(ex, ey), 0.0);
    return outside + inside;
}

// Newton on the stationary condition of the squared distance from (u, v) to the arc at t: the
// derivative of (p - e(t)) . e'(t), with e(t) = (a cos t, b sin t). Clamped to the quarter turn.
double newton_step(double a, double b, double u, double v, double t) noexcept {
    const double c = std::cos(t);
    const double s = std::sin(t);
    const double f = -a * u * s + b * v * c + (a * a - b * b) * s * c;
    const double fp = -a * u * c - b * v * s + (a * a - b * b) * (c * c - s * s);
    if (fp == 0.0 || !std::isfinite(f) || !std::isfinite(fp)) {
        return t;
    }
    return std::clamp(t - f / fp, 0.0, k_half_pi);
}

double arc_point_distance(double a, double b, double u, double v, double t) noexcept {
    return std::hypot(u - a * std::cos(t), v - b * std::sin(t));
}

// Distance from (u, v), both >= 0, to the quarter arc of semi-axes a, b. Every sampled point is a
// real point of the arc, so the minimum over the samples is an upper bound that converges to the
// true distance; the two ends of the quarter turn are always sampled.
double quarter_arc_distance(double a, double b, double u, double v) noexcept {
    double t = std::atan2(v / b, u / a);
    double best =
        std::min(arc_point_distance(a, b, u, v, 0.0), arc_point_distance(a, b, u, v, k_half_pi));
    for (int i = 0; i < k_newton_steps; ++i) {
        t = newton_step(a, b, u, v, t);
        best = std::min(best, arc_point_distance(a, b, u, v, t));
    }
    return best;
}

// Signed: negative inside the ellipse of radii (a, b) centred at the origin, where (u, v) is
// measured.
double ellipse_corner_distance(double a, double b, double u, double v) noexcept {
    const double k = (u / a) * (u / a) + (v / b) * (v / b);
    const double d = quarter_arc_distance(a, b, u, v);
    return k < 1.0 ? -d : d;
}

// Distance in the quadrant of (lx, ly), measured from the centre of a box of half sides hw, hh.
// A corner zone (beyond the corner centre on both axes) uses its arc; every other place uses the
// box.
double rounded_box_distance(double hw, double hh, const clip_shape_corners &c, double lx,
                            double ly) noexcept {
    const bool right = lx >= 0.0;
    const bool bottom = ly >= 0.0;
    const double qx = std::fabs(lx);
    const double qy = std::fabs(ly);
    const clip_shape_radius r = quadrant_radius(c, right, bottom);
    const double cxq = hw - r.rx;
    const double cyq = hh - r.ry;
    if (r.rx > 0.0 && r.ry > 0.0 && qx > cxq && qy > cyq) {
        return ellipse_corner_distance(r.rx, r.ry, qx - cxq, qy - cyq);
    }
    return box_distance(hw, hh, qx, qy);
}

// --- Reduction: clamp the edges that lie beyond the bound, keep every visible edge where it is.
// ---

bool radii_within(const clip_shape_corners &c, double bound) noexcept {
    const std::array<clip_shape_radius, 4> all{c.top_left, c.top_right, c.bottom_right,
                                               c.bottom_left};
    return std::all_of(all.begin(), all.end(),
                       [bound](clip_shape_radius r) { return r.rx <= bound && r.ry <= bound; });
}

bool box_within(const clip_shape &s, double lo_x, double hi_x, double lo_y, double hi_y) noexcept {
    return s.x >= lo_x && s.x + s.w <= hi_x && s.y >= lo_y && s.y + s.h <= hi_y;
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
    const double ox = fitted.x + fitted.w * 0.5;
    const double oy = fitted.y + fitted.h * 0.5;
    const double cosine = std::cos(fitted.turn_radians);
    const double sine = std::sin(fitted.turn_radians);
    const double grow = fitted.edge == clip_shape_edge::smooth ? 0.5 : 0.0;
    // World axes in the local frame: x is (cos, -sin), y is (sin, cos), as gltfx_transform turns.
    const double right = support(arcs, ox, oy, cosine, -sine);
    const double left = support(arcs, ox, oy, -cosine, sine);
    const double down = support(arcs, ox, oy, sine, cosine);
    const double up = support(arcs, ox, oy, -sine, -cosine);
    return clip_shape_extent{.x0 = ox - left - grow,
                             .y0 = oy - up - grow,
                             .x1 = ox + right + grow,
                             .y1 = oy + down + grow};
}

double clip_shape_signed_distance(const clip_shape &fitted, double px, double py) noexcept {
    const double hw = fitted.w * 0.5;
    const double hh = fitted.h * 0.5;
    const double dx = px - (fitted.x + hw);
    const double dy = py - (fitted.y + hh);
    const double cosine = std::cos(fitted.turn_radians);
    const double sine = std::sin(fitted.turn_radians);
    const double lx = dx * cosine + dy * sine;
    const double ly = -dx * sine + dy * cosine;
    return rounded_box_distance(hw, hh, fitted.corners, lx, ly);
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
    const double lo_x = -bound;
    const double hi_x = surface_w + bound;
    const double lo_y = -bound;
    const double hi_y = surface_h + bound;
    if (!radii_within(shape.corners, bound)) {
        return false;
    }
    if (shape.turn_radians != 0.0) {
        return box_within(shape, lo_x, hi_x, lo_y, hi_y);
    }
    clip_shape reduced = shape;
    clamp_axis(reduced.x, reduced.w, lo_x, hi_x);
    clamp_axis(reduced.y, reduced.h, lo_y, hi_y);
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
