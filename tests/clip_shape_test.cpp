// SPDX-License-Identifier: AGPL-3.0-or-later
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "draw2d/clip_shape.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_shape_test.cpp - R2D-CLIP-SHAPE, slice F1: the pure atoms of a turned, rounded clip shape.
// Every expected value is a literal, or a hand computation written next to its literal, taken from
// the geometry of the shape and never from the formula under test (GL-20). Surface used for the
// reduction cases: 100 x 60 pixels.

namespace {

using glintfx::draw2d::clip_shape;
using glintfx::draw2d::clip_shape_bounds;
using glintfx::draw2d::clip_shape_corners;
using glintfx::draw2d::clip_shape_coverage;
using glintfx::draw2d::clip_shape_edge;
using glintfx::draw2d::clip_shape_extent;
using glintfx::draw2d::clip_shape_fitted;
using glintfx::draw2d::clip_shape_is_valid;
using glintfx::draw2d::clip_shape_radius;
using glintfx::draw2d::clip_shape_reduce_for_surface;
using glintfx::draw2d::clip_shape_signed_distance;

constexpr double k_pi = 3.14159265358979323846;
constexpr double k_root_half = 0.70710678118654752440; // sqrt(2) / 2, the cosine of 45 degrees
constexpr double k_tolerance = 1e-9;
constexpr float k_coverage_tolerance = 1e-6F;
constexpr double k_half_pi_test = 1.57079632679489661923;

bool near(double a, double b) { return std::fabs(a - b) <= k_tolerance; }

clip_shape_radius radius(double rx, double ry) { return clip_shape_radius{.rx = rx, .ry = ry}; }

// A hard or smooth rectangle at (x, y) of size (w, h), all corners square, no turn.
clip_shape plain_rect(double x, double y, double w, double h, clip_shape_edge edge) {
    clip_shape s{};
    s.x = x;
    s.y = y;
    s.w = w;
    s.h = h;
    s.edge = edge;
    return s;
}

// The same rectangle with every corner radius set to r on both axes.
clip_shape rounded_rect(double x, double y, double w, double h, double r, clip_shape_edge edge) {
    clip_shape s = plain_rect(x, y, w, h, edge);
    s.corners = clip_shape_corners{radius(r, r), radius(r, r), radius(r, r), radius(r, r)};
    return s;
}

// --- Validity: NaN, infinity, negative sizes and radii are refused; zero is an empty shape. ---

void refuses_nan_infinity_and_negative_values() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    GLINTFX_CHECK(clip_shape_is_valid(plain_rect(0, 0, 10, 10, clip_shape_edge::smooth)));
    GLINTFX_CHECK(!clip_shape_is_valid(plain_rect(nan, 0, 10, 10, clip_shape_edge::smooth)));
    GLINTFX_CHECK(!clip_shape_is_valid(plain_rect(0, inf, 10, 10, clip_shape_edge::smooth)));
    GLINTFX_CHECK(!clip_shape_is_valid(plain_rect(0, 0, -1, 10, clip_shape_edge::smooth)));
    GLINTFX_CHECK(!clip_shape_is_valid(plain_rect(0, 0, 10, nan, clip_shape_edge::smooth)));
    clip_shape turned = plain_rect(0, 0, 10, 10, clip_shape_edge::hard);
    turned.turn_radians = inf;
    GLINTFX_CHECK(!clip_shape_is_valid(turned));
    clip_shape negative_radius = rounded_rect(0, 0, 10, 10, 2.0, clip_shape_edge::smooth);
    negative_radius.corners.bottom_left = radius(-2.0, 2.0);
    GLINTFX_CHECK(!clip_shape_is_valid(negative_radius));
    GLINTFX_CHECK(clip_shape_is_valid(plain_rect(0, 0, 0.0, 10, clip_shape_edge::hard)));
    GLINTFX_CHECK(clip_shape_is_valid(plain_rect(0, 0, -0.0, 10, clip_shape_edge::hard)));
}

// A value-initialised shape is smooth, so the default edge is the soft one (§0 of the plan).
void value_initialised_shape_is_smooth() {
    const clip_shape s{};
    GLINTFX_CHECK(s.edge == clip_shape_edge::smooth);
    GLINTFX_CHECK(static_cast<int>(s.edge) == 0);
}

// --- Hard edge: a pixel is inside when its CENTRE is inside, 0.4 px either side of an arc. ---

// Corner of radius 10 at the top left of a rectangle at (0, 0). Its arc centre is (10, 10). A point
// 0.4 px outside the arc lies at distance 10.4 from the arc centre along the diagonal, and a point
// 0.4 px inside at 9.6. Both are placed by geometry: centre + (r + e) * (-k_root_half,
// -k_root_half).
void hard_corner_arc_half_pixel_each_side() {
    const clip_shape s = rounded_rect(0, 0, 100, 60, 10.0, clip_shape_edge::hard);
    const double outside_x = 10.0 - 10.4 * k_root_half;
    const double outside_y = 10.0 - 10.4 * k_root_half;
    const double inside_x = 10.0 - 9.6 * k_root_half;
    const double inside_y = 10.0 - 9.6 * k_root_half;
    GLINTFX_CHECK(near(clip_shape_signed_distance(s, outside_x, outside_y), 0.4));
    GLINTFX_CHECK(near(clip_shape_signed_distance(s, inside_x, inside_y), -0.4));
    GLINTFX_CHECK(clip_shape_coverage(s, outside_x, outside_y) == 0.0F);
    GLINTFX_CHECK(clip_shape_coverage(s, inside_x, inside_y) == 1.0F);
}

// --- Smooth edge: coverage is clamp(0.5 - d, 0, 1). Straight side and arc alike. ---

// A straight left edge at x = 10.25. Pixel centre 10.5 is 0.25 px inside: coverage 0.75.
// Centre 9.5 is 0.75 px outside: coverage 0. Centre 11.5 is 1.25 px inside: coverage 1.
void smooth_straight_band_is_partial_only_on_the_band() {
    const clip_shape s = plain_rect(10.25, 0, 60, 60, clip_shape_edge::smooth);
    GLINTFX_CHECK(near(clip_shape_coverage(s, 10.5, 30.5), 0.75));
    GLINTFX_CHECK(clip_shape_coverage(s, 9.5, 30.5) == 0.0F);
    GLINTFX_CHECK(clip_shape_coverage(s, 11.5, 30.5) == 1.0F);
}

// The arc of radius 10 with a point 0.4 px outside has coverage 0.5 - 0.4 = 0.1.
void smooth_corner_band_follows_the_arc() {
    const clip_shape s = rounded_rect(0, 0, 100, 60, 10.0, clip_shape_edge::smooth);
    const double outside_x = 10.0 - 10.4 * k_root_half;
    const double outside_y = 10.0 - 10.4 * k_root_half;
    GLINTFX_CHECK(std::fabs(clip_shape_coverage(s, outside_x, outside_y) - 0.1F) <=
                  k_coverage_tolerance);
}

// Fail closed: a point the atom cannot place (NaN) gives coverage 0, never a paint.
void nan_point_fails_closed() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    GLINTFX_CHECK(
        clip_shape_coverage(plain_rect(0, 0, 10, 10, clip_shape_edge::smooth), nan, 1.0) == 0.0F);
    GLINTFX_CHECK(clip_shape_coverage(plain_rect(0, 0, 10, 10, clip_shape_edge::hard), 1.0, nan) ==
                  0.0F);
}

// --- Elliptical corner: rx 20, ry 5. The arc point at parameter pi/4 has offset (-20 cos, -5 sin).
// ---

void elliptical_corner_point_on_the_arc_is_at_distance_zero() {
    // Corner centre (20, 5) for a rectangle at (0, 0) with top left radius (20, 5).
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.corners.top_left = radius(20.0, 5.0);
    const double on_arc_x = 20.0 - 20.0 * k_root_half;
    const double on_arc_y = 5.0 - 5.0 * k_root_half;
    GLINTFX_CHECK(std::fabs(clip_shape_signed_distance(s, on_arc_x, on_arc_y)) <= 1e-6);
    // The point (20, 5) is the arc centre. Its nearest arc point is 5 px away along y (the
    // semi-axis ry), and it is inside: the distance is -5. A placeholder returning 0 fails here.
    GLINTFX_CHECK(near(clip_shape_signed_distance(s, 20.0, 5.0), -5.0));
}

// --- Turn: a rectangle turned 45 degrees about (50, 50). Its four corners are known points. ---

// Half sides 10 about (50, 50). Local corner (10, 10) turns to (50 - 0, 50 + 10 sqrt2) =
// (50, 64.142); (10, -10) to (64.142, 50); (-10, -10) to (50, 35.858); (-10, 10) to (35.858, 50).
void turned_rect_has_four_known_corner_points() {
    clip_shape s = plain_rect(40, 40, 20, 20, clip_shape_edge::hard);
    s.turn_radians = k_pi / 4.0;
    const double r = 10.0 * std::sqrt(2.0);
    GLINTFX_CHECK(std::fabs(clip_shape_signed_distance(s, 50.0, 50.0 + r)) <= 1e-6);
    GLINTFX_CHECK(std::fabs(clip_shape_signed_distance(s, 50.0 + r, 50.0)) <= 1e-6);
    GLINTFX_CHECK(std::fabs(clip_shape_signed_distance(s, 50.0, 50.0 - r)) <= 1e-6);
    GLINTFX_CHECK(std::fabs(clip_shape_signed_distance(s, 50.0 - r, 50.0)) <= 1e-6);
    // One pixel beyond the top corner along the vertical: outside by exactly 1 px.
    GLINTFX_CHECK(near(clip_shape_signed_distance(s, 50.0, 50.0 + r + 1.0), 1.0));
}

// --- Radii: 60 + 60 on a side of 100 scale every radius by 100 / 120 = 5 / 6. ---

void radii_that_do_not_fit_scale_every_corner() {
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::smooth);
    s.corners.top_left = radius(60.0, 10.0);
    s.corners.top_right = radius(60.0, 10.0);
    s.corners.bottom_left = radius(10.0, 10.0);
    s.corners.bottom_right = radius(10.0, 10.0);
    const clip_shape f = clip_shape_fitted(s);
    const double scale = 100.0 / 120.0;
    // All eight radii, one check each: the scale reaches every corner, not only the top ones.
    GLINTFX_CHECK(near(f.corners.top_left.rx, 60.0 * scale));
    GLINTFX_CHECK(near(f.corners.top_left.ry, 10.0 * scale));
    GLINTFX_CHECK(near(f.corners.top_right.rx, 60.0 * scale));
    GLINTFX_CHECK(near(f.corners.top_right.ry, 10.0 * scale));
    GLINTFX_CHECK(near(f.corners.bottom_right.rx, 10.0 * scale));
    GLINTFX_CHECK(near(f.corners.bottom_right.ry, 10.0 * scale));
    GLINTFX_CHECK(near(f.corners.bottom_left.rx, 10.0 * scale));
    GLINTFX_CHECK(near(f.corners.bottom_left.ry, 10.0 * scale));
}

// --- Large asymmetric corners that cross the centre line. A corner whose radius passes half the
// side owns points on the other side of the centre, so the corner must be chosen by its zone, never
// by the sign of the offset from the centre. Every radius below fits its CSS sums, so none is
// scaled. Hand check of the first case: the top left corner has radii (90, 30), so its centre is
// (90, 30). The point (60, 1) is in its zone (60 < 90 and 1 < 30). Its ellipse term is (30/90)^2 +
// (29/30)^2 = 1/9 + 841/900 = 941/900 > 1, so the point is outside. ---

// Corner zone test in screen pixels: the point lies beyond the corner centre on both axes, and
// outside that corner's ellipse. Written from the ellipse inequality, not from the distance
// formula.
bool outside_corner_zone(double px, double py, double ox, double oy, clip_shape_radius r, bool left,
                         bool top) {
    const bool in_zone = (left ? px < ox : px > ox) && (top ? py < oy : py > oy);
    const double k =
        ((px - ox) / r.rx) * ((px - ox) / r.rx) + ((py - oy) / r.ry) * ((py - oy) / r.ry);
    return in_zone && k > 1.0;
}

// Inside by the four corner ellipses and the box, in screen pixels, for a hard unturned shape.
bool inside_by_oracle(const clip_shape &s, double px, double py) {
    const double x1 = s.x + s.w;
    const double y1 = s.y + s.h;
    const clip_shape_corners &c = s.corners;
    if (px < s.x || px > x1 || py < s.y || py > y1) {
        return false;
    }
    if (outside_corner_zone(px, py, s.x + c.top_left.rx, s.y + c.top_left.ry, c.top_left, true,
                            true)) {
        return false;
    }
    if (outside_corner_zone(px, py, x1 - c.top_right.rx, s.y + c.top_right.ry, c.top_right, false,
                            true)) {
        return false;
    }
    if (outside_corner_zone(px, py, x1 - c.bottom_right.rx, y1 - c.bottom_right.ry, c.bottom_right,
                            false, false)) {
        return false;
    }
    return !outside_corner_zone(px, py, s.x + c.bottom_left.rx, y1 - c.bottom_left.ry,
                                c.bottom_left, true, false);
}

// Shape A: tl (90, 30) crosses the centre line; br (70, 25) crosses it too. CSS sums all fit.
clip_shape shape_big_top_left() {
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.corners = clip_shape_corners{radius(90, 30), radius(10, 20), radius(70, 25), radius(20, 25)};
    return s;
}

// Shape B: the mirror of A in x. tr (90, 30) crosses the centre line; bl (70, 25) crosses it too.
clip_shape shape_big_top_right() {
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.corners = clip_shape_corners{radius(10, 20), radius(90, 30), radius(20, 25), radius(70, 25)};
    return s;
}

// Shape C: tl and br both (90, 50), opposite corners that overlap in the middle. A point inside one
// ellipse and outside the other must be outside the shape: no first-match rule may pass it.
clip_shape shape_overlapping_diagonal() {
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.corners = clip_shape_corners{radius(90, 50), radius(0, 0), radius(90, 50), radius(0, 0)};
    return s;
}

void big_corner_crossing_the_centre_line_is_outside() {
    // (60, 1) is outside the top left ellipse (941/900 > 1), and its offset from the centre is +x.
    GLINTFX_CHECK(clip_shape_coverage(shape_big_top_left(), 60.0, 1.0) == 0.0F);
    // (40.5, 1.5) is outside the top right ellipse of shape B: centre (10, 30), radii (90, 30),
    // (30.5/90)^2 + (28.5/30)^2 = 0.11488 + 0.9025 > 1, and its offset from the centre is -x.
    GLINTFX_CHECK(clip_shape_coverage(shape_big_top_right(), 40.5, 1.5) == 0.0F);
    // (45.5, 59.5) is outside the bottom right ellipse of shape A: centre (30, 35), radii (70, 25),
    // (15.5/70)^2 + (24.5/25)^2 = 0.04903 + 0.9604 > 1, and its offset from the centre is -x.
    GLINTFX_CHECK(clip_shape_coverage(shape_big_top_left(), 45.5, 59.5) == 0.0F);
    // (55.5, 59.5) is outside the bottom left ellipse of shape B: centre (70, 35), radii (70, 25),
    // (14.5/70)^2 + (24.5/25)^2 = 0.04291 + 0.9604 > 1, and its offset from the centre is +x.
    GLINTFX_CHECK(clip_shape_coverage(shape_big_top_right(), 55.5, 59.5) == 0.0F);
    // A point inside the top left ellipse keeps coverage 1: (60, 10), (30/90)^2 + (20/30)^2 = 5/9
    // < 1.
    GLINTFX_CHECK(clip_shape_coverage(shape_big_top_left(), 60.0, 10.0) == 1.0F);
}

// Every pixel centre of the 100 x 60 surface agrees with the corner-ellipse oracle, for the three
// shapes, and the sweep really visits 6000 centres each time (GL-40: a sweep that swept nothing
// fails).
void big_corners_agree_with_the_ellipse_oracle_on_every_pixel() {
    const clip_shape shapes[3] = {shape_big_top_left(), shape_big_top_right(),
                                  shape_overlapping_diagonal()};
    for (const clip_shape &s : shapes) {
        int swept = 0;
        int mismatches = 0;
        for (int row = 0; row < 60; ++row) {
            for (int col = 0; col < 100; ++col) {
                const double px = col + 0.5;
                const double py = row + 0.5;
                const float c = clip_shape_coverage(s, px, py);
                const bool want = inside_by_oracle(s, px, py);
                ++swept;
                if ((c == 1.0F) != want || (c != 1.0F && c != 0.0F)) {
                    ++mismatches;
                }
            }
        }
        GLINTFX_CHECK(swept == 6000);
        GLINTFX_CHECK(mismatches == 0);
    }
}

// A zero radius on either axis makes a square corner: pixel centre (0.5, 0.5) is inside.
void zero_axis_radius_makes_a_square_corner() {
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.corners.top_left = radius(10.0, 0.0);
    const clip_shape f = clip_shape_fitted(s);
    GLINTFX_CHECK(f.corners.top_left.rx == 0.0 && f.corners.top_left.ry == 0.0);
    GLINTFX_CHECK(clip_shape_coverage(f, 0.5, 0.5) == 1.0F);
}

// --- Bounds: a 100 x 60 rectangle turned 30 degrees about (50, 30). By hand: ---
// half extent in x = 50 cos30 + 30 sin30 = 43.30127 + 15 = 58.30127
// half extent in y = 50 sin30 + 30 cos30 = 25 + 25.98076 = 50.98076
void bounds_of_a_turned_rect_match_the_hand_value() {
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.turn_radians = k_pi / 6.0;
    const clip_shape_extent e = clip_shape_bounds(clip_shape_fitted(s));
    GLINTFX_CHECK(std::fabs(e.x0 - (50.0 - 58.30127)) <= 1e-4);
    GLINTFX_CHECK(std::fabs(e.x1 - (50.0 + 58.30127)) <= 1e-4);
    GLINTFX_CHECK(std::fabs(e.y0 - (30.0 - 50.98076)) <= 1e-4);
    GLINTFX_CHECK(std::fabs(e.y1 - (30.0 + 50.98076)) <= 1e-4);
}

// A smooth edge grows the box by exactly 0.5 px on each side, for the band of §3.6.
void smooth_bounds_grow_by_half_a_pixel() {
    clip_shape hard = plain_rect(10, 20, 30, 40, clip_shape_edge::hard);
    clip_shape smooth = plain_rect(10, 20, 30, 40, clip_shape_edge::smooth);
    const clip_shape_extent h = clip_shape_bounds(clip_shape_fitted(hard));
    const clip_shape_extent m = clip_shape_bounds(clip_shape_fitted(smooth));
    GLINTFX_CHECK(near(h.x0, 10.0) && near(h.y0, 20.0) && near(h.x1, 40.0) && near(h.y1, 60.0));
    GLINTFX_CHECK(near(m.x0, 9.5) && near(m.y0, 19.5) && near(m.x1, 40.5) && near(m.y1, 60.5));
}

// --- Direction of the turn: a 90 degree turn of the top right corner lands on (80, 80). ---
// Offset of that corner from the centre (50, 30) is (50, -30); a +90 turn gives (30, 50).
// So the corner sits at (80, 80). The pixel centre (79.5, 79.5) is inside; (80.5, 80.5) is not.
// A -90 turn would put that corner at (20, -20), and both pixels would be outside.
void ninety_degree_turn_lands_on_the_known_pixel() {
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.turn_radians = k_pi / 2.0;
    const clip_shape f = clip_shape_fitted(s);
    GLINTFX_CHECK(clip_shape_coverage(f, 79.5, 79.5) == 1.0F);
    GLINTFX_CHECK(clip_shape_coverage(f, 80.5, 80.5) == 0.0F);
}

// --- Reduction: an edge at 1e30 px is brought to a bounded frame, and the visible edge stays. ---
// Rect from x = 30.25 to x = 1e30 (w = 1e30 rounds to the same double), y = 0, h = 60, hard.
// After reduction the right edge is at 100 + 131074 (twice the radius ceiling, plus 2), so the
// rectangle is [30.25, 131174). Columns 31..99 are inside (69 columns), columns 0..29 are outside,
// and column 30 is the band: its centre 30.5 is 0.25 px inside the left edge, smooth coverage 0.75.
void huge_rect_reduces_with_its_visible_edge_in_place() {
    clip_shape s = plain_rect(30.25, 0.0, 1e30, 60.0, clip_shape_edge::smooth);
    GLINTFX_CHECK(clip_shape_reduce_for_surface(s, 100.0, 60.0));
    GLINTFX_CHECK(near(s.x, 30.25));
    GLINTFX_CHECK(near(s.x + s.w, 131174.0));
    const clip_shape f = clip_shape_fitted(s);
    int inside = 0;
    int outside = 0;
    int band = 0;
    int swept = 0;
    for (int row = 0; row < 60; ++row) {
        for (int col = 0; col < 100; ++col) {
            const float c = clip_shape_coverage(f, col + 0.5, row + 0.5);
            ++swept;
            if (c == 1.0F) {
                ++inside;
            } else if (c == 0.0F) {
                ++outside;
            } else {
                ++band;
            }
        }
    }
    GLINTFX_CHECK(swept == 6000);
    GLINTFX_CHECK(inside == 69 * 60);
    GLINTFX_CHECK(outside == 30 * 60);
    GLINTFX_CHECK(band == 1 * 60);
    GLINTFX_CHECK(std::fabs(clip_shape_coverage(f, 30.5, 30.5) - 0.75F) <= k_coverage_tolerance);
}

// A turned huge shape is not reduced: the atom says so and leaves it untouched (declared, §3.8).
void turned_huge_shape_is_refused_by_the_reduction() {
    clip_shape s = plain_rect(30.25, 0.0, 1e30, 60.0, clip_shape_edge::smooth);
    s.turn_radians = 0.3;
    const clip_shape before = s;
    GLINTFX_CHECK(!clip_shape_reduce_for_surface(s, 100.0, 60.0));
    GLINTFX_CHECK(s.w == before.w && s.x == before.x);
}

// --- Turned reduction (R2D-CLIP-SHAPE F1b): a turned strip whose far ends lie 5e5 px beyond the
// surface, while its long sides cross the surface, is brought to a bounded local frame. Every
// surface pixel keeps its coverage. The reference is the shape itself in double: at this magnitude
// the double error is about 1e-11 px, far below the float tolerance.
void turned_far_ends_reduce_and_keep_every_pixel() {
    constexpr double angles[] = {0.5235987755982988, 0.7853981633974483, 1.5707963267948966,
                                 2.9670597283903604};
    for (const double angle : angles) {
        clip_shape before = plain_rect(50.0 - 5.0e5, 0.0, 1.0e6, 60.0, clip_shape_edge::smooth);
        before.corners = clip_shape_corners{radius(8.0, 8.0), radius(40.0, 20.0),
                                            radius(40.0, 20.0), radius(8.0, 8.0)};
        before.turn_radians = angle;
        clip_shape after = before;
        GLINTFX_CHECK(clip_shape_reduce_for_surface(after, 100.0, 60.0));
        // Local bound: the surface box in the strip's frame, grown by 131074 (twice the radius
        // ceiling, plus 2) on each end.
        GLINTFX_CHECK(after.w <= 262600.0);
        GLINTFX_CHECK(after.h <= 400.0);
        const clip_shape fb = clip_shape_fitted(before);
        const clip_shape fa = clip_shape_fitted(after);
        int partial = 0;
        for (int row = 0; row < 60; ++row) {
            for (int col = 0; col < 100; ++col) {
                const float cb = clip_shape_coverage(fb, col + 0.5, row + 0.5);
                const float ca = clip_shape_coverage(fa, col + 0.5, row + 0.5);
                GLINTFX_CHECK(std::fabs(cb - ca) <= k_coverage_tolerance);
                if (cb > 0.0F && cb < 1.0F) {
                    ++partial;
                }
            }
        }
        // The visible sides must cross the surface, or the comparison above proves nothing.
        GLINTFX_CHECK(partial > 0);
    }
}

// --- Round 3: the distance to a large elongated corner, and the exact bounds. ---
// The expected distance is a dense sampling of the quarter arc (one million points), which shares
// no code with the atom: it is the geometry of the corner, not its formula. The corner sits at the
// bottom left of a box of half sides (hw, hh); u = cx - px and v = py - cy are measured from the
// corner centre, which is the arc's own centre.
double dense_arc_distance(double rx, double ry, double u, double v) {
    constexpr int samples = 1000000;
    double best = std::numeric_limits<double>::infinity();
    for (int i = 0; i <= samples; ++i) {
        const double t = k_half_pi_test * i / samples;
        best = std::min(best, std::hypot(u - rx * std::cos(t), v - ry * std::sin(t)));
    }
    return best;
}

// Expected smooth coverage of a point of a box w x h whose only rounded corner is the bottom left
// (rx, ry). The box owns the point when the corner does not: the signed distance is the larger of
// the box and the corner, as the rounded shape is the box cut by the corner.
double expected_bottom_left_coverage(double w, double h, double rx, double ry, double px,
                                     double py) {
    const double cx = rx;
    const double cy = h - ry;
    const double u = cx - px;
    const double v = py - cy;
    const double ex = std::max(px - w, -px);
    const double ey = std::max(py - h, -py);
    const double box_d =
        std::hypot(std::max(ex, 0.0), std::max(ey, 0.0)) + std::min(std::max(ex, ey), 0.0);
    double corner_d = std::numeric_limits<double>::infinity();
    if (u > 0.0 && v > 0.0) {
        const double k = (u / rx) * (u / rx) + (v / ry) * (v / ry);
        const double d = dense_arc_distance(rx, ry, u, v);
        corner_d = k < 1.0 ? -d : d;
    }
    const double d = std::max(box_d, corner_d);
    return std::clamp(0.5 - d, 0.0, 1.0);
}

void elongated_corner_band_matches_the_dense_oracle() {
    // Case 1: box 10 x 100, corner 0.5 x 10. The point (0.4608, 98.9658) is inside, and its band
    // coverage is 0.68129 (the reviewer's reference, round 2).
    clip_shape a = plain_rect(0, 0, 10, 100, clip_shape_edge::smooth);
    a.corners.bottom_left = radius(0.5, 10.0);
    const double ax = 0.4608;
    const double ay = 98.9658;
    const double want_a = expected_bottom_left_coverage(10, 100, 0.5, 10.0, ax, ay);
    GLINTFX_CHECK(std::fabs(want_a - 0.68129) <= 1e-4);
    GLINTFX_CHECK(std::fabs(clip_shape_coverage(a, ax, ay) - want_a) <= 1e-4);
    // Case 2: box 40 x 200, corner 1 x 4. The point (0.8, 199.0) gives 0.94218 (round 2).
    clip_shape b = plain_rect(0, 0, 40, 200, clip_shape_edge::smooth);
    b.corners.bottom_left = radius(1.0, 4.0);
    const double want_b = expected_bottom_left_coverage(40, 200, 1.0, 4.0, 0.8, 199.0);
    GLINTFX_CHECK(std::fabs(want_b - 0.94218) <= 1e-4);
    GLINTFX_CHECK(std::fabs(clip_shape_coverage(b, 0.8, 199.0) - want_b) <= 1e-4);
}

// The bounds are the extent of the rounded shape itself. Sampled boundary: the four quarter arcs in
// the unrotated frame, then the turn of gltfx_transform; the extent of those points is the truth.
clip_shape_extent sampled_extent(const clip_shape &s) {
    constexpr int per_arc = 200000;
    const double hw = s.w * 0.5;
    const double hh = s.h * 0.5;
    const double cs = std::cos(s.turn_radians);
    const double sn = std::sin(s.turn_radians);
    clip_shape_extent e{.x0 = 1e300, .y0 = 1e300, .x1 = -1e300, .y1 = -1e300};
    const clip_shape_radius rs[4] = {s.corners.top_left, s.corners.top_right,
                                     s.corners.bottom_right, s.corners.bottom_left};
    const double sx[4] = {-1.0, 1.0, 1.0, -1.0};
    const double sy[4] = {-1.0, -1.0, 1.0, 1.0};
    for (int c = 0; c < 4; ++c) {
        for (int i = 0; i <= per_arc; ++i) {
            const double t = k_half_pi_test * i / per_arc;
            const double lx = sx[c] * (hw - rs[c].rx + rs[c].rx * std::cos(t));
            const double ly = sy[c] * (hh - rs[c].ry + rs[c].ry * std::sin(t));
            const double wx = s.x + hw + lx * cs - ly * sn;
            const double wy = s.y + hh + lx * sn + ly * cs;
            e.x0 = std::min(e.x0, wx);
            e.x1 = std::max(e.x1, wx);
            e.y0 = std::min(e.y0, wy);
            e.y1 = std::max(e.y1, wy);
        }
    }
    return e;
}

void bounds_of_a_big_corner_are_the_shape_extent() {
    // Shape A of the round 2 tests: top left (90, 30) reaches past the centre line, and its full
    // ellipse would put the box at x = 180. The true extent is the box itself at turn 0.
    clip_shape s = plain_rect(0, 0, 100, 60, clip_shape_edge::hard);
    s.corners = clip_shape_corners{radius(90, 30), radius(10, 20), radius(70, 25), radius(20, 25)};
    const clip_shape_extent got0 = clip_shape_bounds(clip_shape_fitted(s));
    GLINTFX_CHECK(near(got0.x0, 0.0) && near(got0.x1, 100.0));
    GLINTFX_CHECK(near(got0.y0, 0.0) && near(got0.y1, 60.0));
    s.turn_radians = 0.4;
    const clip_shape_extent want = sampled_extent(clip_shape_fitted(s));
    const clip_shape_extent got = clip_shape_bounds(clip_shape_fitted(s));
    GLINTFX_CHECK(std::fabs(got.x0 - want.x0) <= 1e-6 && std::fabs(got.x1 - want.x1) <= 1e-6);
    GLINTFX_CHECK(std::fabs(got.y0 - want.y0) <= 1e-6 && std::fabs(got.y1 - want.y1) <= 1e-6);
}

// --- Boundary oracle (R2D-CLIP-SHAPE F1, round 4). The boundary of a fitted box is written as
// chords: each quarter arc is a dense polyline (k_oracle_arc_chords chords, uniform in the angle),
// each straight edge is one exact chord. The distance is the least chord distance; the sign is the
// parity of a ray cast over the same chords. The oracle shares no code with the atom: it is the
// geometry of the boundary, not its formula. The chord error of a quarter arc is about dt^2 *
// max(rx, ry) / 8, far below the coverage limit at 8000 chords. ---

struct chord {
    double ax = 0.0;
    double ay = 0.0;
    double bx = 0.0;
    double by = 0.0;
};

struct boundary {
    std::vector<chord> arcs;  // dense chords of the four quarter arcs, in local coordinates
    std::vector<chord> edges; // the four straight edges, in local coordinates
};

struct sweep_stats {
    int checked = 0;
    double worst = 0.0; // the largest coverage error against the oracle
};

constexpr int k_oracle_arc_chords = 8000;
constexpr double k_oracle_tolerance = 1e-4; // the limit of the elongated tests, in coverage
constexpr int k_points_per_shape = 150;

// A uniform double in [0, 1) from the 53 high bits of the engine; the standard distributions are
// not portable, the engine is.
double unit(std::mt19937_64 &rng) { return static_cast<double>(rng() >> 11) * 0x1.0p-53; }

// Adds the dense chords of one quarter arc with centre (cx, cy) and quadrant (sx, sy); a zero axis
// makes no arc, and the straight edges meet at the corner point.
void add_arc(boundary &b, double cx, double cy, double sx, double sy, clip_shape_radius r) {
    if (!(r.rx > 0.0 && r.ry > 0.0)) {
        return;
    }
    double px = cx + sx * r.rx;
    double py = cy;
    for (int i = 1; i <= k_oracle_arc_chords; ++i) {
        const double t = k_half_pi_test * i / k_oracle_arc_chords;
        const double nx = cx + sx * r.rx * std::cos(t);
        const double ny = cy + sy * r.ry * std::sin(t);
        b.arcs.push_back(chord{px, py, nx, ny});
        px = nx;
        py = ny;
    }
}

// The boundary of a fitted shape in its local frame (origin at the centre, unturned).
boundary boundary_of(const clip_shape &f) {
    const double hw = f.w * 0.5;
    const double hh = f.h * 0.5;
    const clip_shape_corners &c = f.corners;
    boundary b;
    add_arc(b, -(hw - c.top_left.rx), -(hh - c.top_left.ry), -1.0, -1.0, c.top_left);
    add_arc(b, hw - c.top_right.rx, -(hh - c.top_right.ry), 1.0, -1.0, c.top_right);
    add_arc(b, hw - c.bottom_right.rx, hh - c.bottom_right.ry, 1.0, 1.0, c.bottom_right);
    add_arc(b, -(hw - c.bottom_left.rx), hh - c.bottom_left.ry, -1.0, 1.0, c.bottom_left);
    b.edges = {
        chord{-hw + c.top_left.rx, -hh, hw - c.top_right.rx, -hh},
        chord{hw, -hh + c.top_right.ry, hw, hh - c.bottom_right.ry},
        chord{hw - c.bottom_right.rx, hh, -hw + c.bottom_left.rx, hh},
        chord{-hw, hh - c.bottom_left.ry, -hw, -hh + c.top_left.ry},
    };
    return b;
}

double chord_distance(const chord &c, double px, double py) {
    const double ex = c.bx - c.ax;
    const double ey = c.by - c.ay;
    const double len2 = ex * ex + ey * ey;
    double t = 0.0;
    if (len2 > 0.0) {
        t = std::clamp(((px - c.ax) * ex + (py - c.ay) * ey) / len2, 0.0, 1.0);
    }
    return std::hypot(px - (c.ax + t * ex), py - (c.ay + t * ey));
}

// Signed distance to the boundary, negative inside: the least chord distance, and the parity of
// the crossings of a ray cast in +x (each closed boundary is crossed an odd number of times by a
// ray from inside).
double oracle_signed(const boundary &b, double px, double py) {
    double best = std::numeric_limits<double>::infinity();
    int crossings = 0;
    for (const std::vector<chord> *set : {&b.arcs, &b.edges}) {
        for (const chord &c : *set) {
            best = std::min(best, chord_distance(c, px, py));
            if ((c.ay > py) != (c.by > py)) {
                const double xs = c.ax + (py - c.ay) * (c.bx - c.ax) / (c.by - c.ay);
                if (px < xs) {
                    ++crossings;
                }
            }
        }
    }
    return crossings % 2 == 1 ? -best : best;
}

// A point within 1.5 px of the boundary: a chord picked at random, a random place on it, and a
// random offset along its normal. Returns false for a zero-length chord (the caller draws again).
bool band_point(const boundary &b, std::mt19937_64 &rng, double &lx, double &ly) {
    const bool use_edge = b.arcs.empty() || unit(rng) < 0.5;
    const std::vector<chord> &set = use_edge ? b.edges : b.arcs;
    const std::size_t pick = std::min(
        set.size() - 1, static_cast<std::size_t>(unit(rng) * static_cast<double>(set.size())));
    const chord &c = set[pick];
    const double ex = c.bx - c.ax;
    const double ey = c.by - c.ay;
    const double len = std::hypot(ex, ey);
    if (!(len > 0.0)) {
        return false;
    }
    const double t = unit(rng);
    const double s = 3.0 * unit(rng) - 1.5;
    lx = c.ax + t * ex - s * ey / len;
    ly = c.ay + t * ey + s * ex / len;
    return true;
}

// Compares the atom's smooth coverage with the oracle's at `points` band points of the fitted
// shape. A band point is mapped to the world by the turn of gltfx_transform (local -> world).
void compare_band_points(const clip_shape &f, const boundary &b, std::mt19937_64 &rng, int points,
                         sweep_stats &st) {
    const double cx = f.x + f.w * 0.5;
    const double cy = f.y + f.h * 0.5;
    const double cs = std::cos(f.turn_radians);
    const double sn = std::sin(f.turn_radians);
    for (int i = 0; i < points; ++i) {
        double lx = 0.0;
        double ly = 0.0;
        if (!band_point(b, rng, lx, ly)) {
            continue;
        }
        const double d = oracle_signed(b, lx, ly);
        const double want = std::clamp(0.5 - d, 0.0, 1.0);
        const double wx = cx + lx * cs - ly * sn;
        const double wy = cy + lx * sn + ly * cs;
        const double got = static_cast<double>(clip_shape_coverage(f, wx, wy));
        st.worst = std::max(st.worst, std::fabs(got - want));
        ++st.checked;
    }
}

// Compares the atom with the oracle at one local point (the directed cases use it).
void compare_at(const clip_shape &f, const boundary &b, double lx, double ly, sweep_stats &st) {
    const double cx = f.x + f.w * 0.5;
    const double cy = f.y + f.h * 0.5;
    const double cs = std::cos(f.turn_radians);
    const double sn = std::sin(f.turn_radians);
    const double want = std::clamp(0.5 - oracle_signed(b, lx, ly), 0.0, 1.0);
    const double wx = cx + lx * cs - ly * sn;
    const double wy = cy + lx * sn + ly * cs;
    const double got = static_cast<double>(clip_shape_coverage(f, wx, wy));
    st.worst = std::max(st.worst, std::fabs(got - want));
    ++st.checked;
}

// Directed: flattened corners (0.05 x 59.9 and 0.001 x 250), and points on the axes of each corner:
// the centre, the axis lines through it at offsets from 1e-3 to 30 px, and the arc's own end
// points.
void directed_axis_points_match_the_oracle() {
    clip_shape flat_a = plain_rect(0, 0, 10, 120, clip_shape_edge::smooth);
    flat_a.corners = clip_shape_corners{radius(0.05, 59.9), radius(0.05, 59.9), radius(0.05, 59.9),
                                        radius(0.05, 59.9)};
    clip_shape flat_b = plain_rect(0, 0, 10, 520, clip_shape_edge::smooth);
    flat_b.corners = clip_shape_corners{radius(0.001, 250.0), radius(0.001, 250.0),
                                        radius(0.001, 250.0), radius(0.001, 250.0)};
    std::vector<clip_shape> shapes;
    for (const double turn : {0.0, 0.7, -1.3}) {
        clip_shape a = flat_a;
        clip_shape b = flat_b;
        a.turn_radians = turn;
        b.turn_radians = turn;
        shapes.push_back(a);
        shapes.push_back(b);
    }
    constexpr std::array<double, 8> offsets{1e-3, 1e-2, 0.1, 0.5, 1.0, 3.0, 10.0, 30.0};
    sweep_stats st{};
    for (const clip_shape &raw : shapes) {
        const clip_shape f = clip_shape_fitted(raw);
        const boundary b = boundary_of(f);
        const double hw = f.w * 0.5;
        const double hh = f.h * 0.5;
        const clip_shape_corners &c = f.corners;
        const std::array<double, 4> sx{-1.0, 1.0, 1.0, -1.0};
        const std::array<double, 4> sy{-1.0, -1.0, 1.0, 1.0};
        const std::array<clip_shape_radius, 4> rs{c.top_left, c.top_right, c.bottom_right,
                                                  c.bottom_left};
        for (std::size_t k = 0; k < 4; ++k) {
            const clip_shape_radius r = rs[k];
            if (!(r.rx > 0.0 && r.ry > 0.0)) {
                continue;
            }
            const double cx = sx[k] * (hw - r.rx);
            const double cy = sy[k] * (hh - r.ry);
            compare_at(f, b, cx, cy, st);
            compare_at(f, b, cx + sx[k] * r.rx, cy, st);
            compare_at(f, b, cx, cy + sy[k] * r.ry, st);
            for (const double o : offsets) {
                for (const double sign : {-1.0, 1.0}) {
                    compare_at(f, b, cx, cy + sign * o, st);
                    compare_at(f, b, cx + sign * o, cy, st);
                }
            }
        }
    }
    GLINTFX_CHECK(st.checked >= 300);
    GLINTFX_CHECK(st.worst <= k_oracle_tolerance);
}

// A random smooth shape, turned and placed off the origin. Some radii are zero on one axis or on
// both; some shapes are 80 times longer than wide; radii are not fitted (the CSS fit does that).
clip_shape random_shape(std::mt19937_64 &rng) {
    clip_shape s = plain_rect(0.0, 0.0, 1.0 + 60.0 * unit(rng), 1.0 + 60.0 * unit(rng),
                              clip_shape_edge::smooth);
    if (unit(rng) < 0.3) {
        s.h = s.w * 80.0;
    }
    if (unit(rng) < 0.5) {
        std::swap(s.w, s.h);
    }
    s.x = 300.0 * unit(rng) - 150.0;
    s.y = 300.0 * unit(rng) - 150.0;
    s.turn_radians = (2.0 * unit(rng) - 1.0) * k_pi;
    const auto corner = [&rng, &s]() {
        double rx = s.w * unit(rng);
        double ry = s.h * unit(rng);
        const double z = unit(rng);
        if (z < 0.12) {
            rx = 0.0;
        } else if (z < 0.2) {
            ry = 0.0;
        } else if (z < 0.24) {
            rx = 0.0;
            ry = 0.0;
        }
        return radius(rx, ry);
    };
    s.corners = clip_shape_corners{corner(), corner(), corner(), corner()};
    return s;
}

void boundary_sweep_matches_the_dense_oracle() {
    sweep_stats st{};
    for (const std::uint64_t seed : {7ULL, 11ULL, 12ULL, 13ULL}) {
        std::mt19937_64 rng(seed);
        for (int k = 0; k < 8; ++k) {
            const clip_shape f = clip_shape_fitted(random_shape(rng));
            compare_band_points(f, boundary_of(f), rng, k_points_per_shape, st);
        }
    }
    GLINTFX_CHECK(st.checked >= 4000);
    GLINTFX_CHECK(st.worst <= k_oracle_tolerance);
}

void named_elongated_points_match_the_oracle() {
    // Case A: box 10 x 100, bottom left radii (0.5, 40), point (0.589, 99.0). The point is beyond
    // the corner centre on the wrong side, yet its nearest boundary is the arc at (0.389, 99): the
    // reference 0.6998 is the exact coverage, and the oracle must give it.
    clip_shape a = plain_rect(0, 0, 10, 100, clip_shape_edge::smooth);
    a.corners.bottom_left = radius(0.5, 40.0);
    const boundary ba = boundary_of(a);
    // The oracle works in the centred frame: the box centre is (5, 50).
    GLINTFX_CHECK(
        std::fabs(std::clamp(0.5 - oracle_signed(ba, 0.589 - 5.0, 99.0 - 50.0), 0.0, 1.0) -
                  0.6998) <= k_oracle_tolerance);
    GLINTFX_CHECK(std::fabs(clip_shape_coverage(a, 0.589, 99.0) - 0.6998) <= k_oracle_tolerance);
    // Case B: box 10 x 100, corner (0.5, 10), point (0.4608, 98.9658), reference 0.68129.
    clip_shape b = plain_rect(0, 0, 10, 100, clip_shape_edge::smooth);
    b.corners.bottom_left = radius(0.5, 10.0);
    GLINTFX_CHECK(std::fabs(clip_shape_coverage(b, 0.4608, 98.9658) - 0.68129) <=
                  k_oracle_tolerance);
    // Case C: box 40 x 200, corner (1, 4), point (0.8, 199.0), reference 0.94218.
    clip_shape c = plain_rect(0, 0, 40, 200, clip_shape_edge::smooth);
    c.corners.bottom_left = radius(1.0, 4.0);
    GLINTFX_CHECK(std::fabs(clip_shape_coverage(c, 0.8, 199.0) - 0.94218) <= k_oracle_tolerance);
}

void degenerate_shapes_match_the_oracle() {
    std::vector<clip_shape> shapes;
    // Zero-length top edge: the top radii sum to the width.
    clip_shape top = plain_rect(0, 0, 10, 20, clip_shape_edge::smooth);
    top.corners = clip_shape_corners{radius(6, 8), radius(4, 8), radius(7, 5), radius(3, 5)};
    shapes.push_back(top);
    // Zero radius on one axis (squared by the fit) and on both, turned.
    clip_shape zero_axis = rounded_rect(0, 0, 30, 40, 6.0, clip_shape_edge::smooth);
    zero_axis.corners.top_left = radius(10.0, 0.0);
    zero_axis.turn_radians = 0.3;
    shapes.push_back(zero_axis);
    clip_shape zero_both = rounded_rect(0, 0, 30, 40, 6.0, clip_shape_edge::smooth);
    zero_both.corners.bottom_right = radius(0.0, 0.0);
    zero_both.turn_radians = -1.1;
    shapes.push_back(zero_both);
    // Full ellipse: every corner takes the half sides, turned.
    clip_shape ellipse = rounded_rect(0, 0, 30, 50, 0.0, clip_shape_edge::smooth);
    ellipse.corners =
        clip_shape_corners{radius(15, 25), radius(15, 25), radius(15, 25), radius(15, 25)};
    ellipse.turn_radians = 0.5;
    shapes.push_back(ellipse);
    // The 80 times elongated boxes, from both ends, with the minor radius on the long side.
    clip_shape thin = rounded_rect(0, 0, 1, 80, 0.0, clip_shape_edge::smooth);
    thin.corners =
        clip_shape_corners{radius(0.5, 40), radius(0.5, 40), radius(0.5, 40), radius(0.5, 40)};
    shapes.push_back(thin);
    clip_shape wide = rounded_rect(0, 0, 160, 2, 0.0, clip_shape_edge::smooth);
    wide.corners.top_left = radius(4.0, 1.0);
    wide.turn_radians = 1.2;
    shapes.push_back(wide);

    sweep_stats st{};
    for (const std::uint64_t seed : {7ULL}) {
        std::mt19937_64 rng(seed);
        for (const clip_shape &raw : shapes) {
            const clip_shape f = clip_shape_fitted(raw);
            compare_band_points(f, boundary_of(f), rng, 400, st);
        }
    }
    GLINTFX_CHECK(st.checked >= 1500);
    GLINTFX_CHECK(st.worst <= k_oracle_tolerance);
}

} // namespace

GLINTFX_TEST(clip_shape_elongated_corner_matches_dense_oracle) {
    elongated_corner_band_matches_the_dense_oracle();
}
GLINTFX_TEST(clip_shape_big_corner_bounds_are_the_shape_extent) {
    bounds_of_a_big_corner_are_the_shape_extent();
}

GLINTFX_TEST(clip_shape_refuses_nan_infinity_and_negative) {
    refuses_nan_infinity_and_negative_values();
}
GLINTFX_TEST(clip_shape_value_initialised_is_smooth) { value_initialised_shape_is_smooth(); }
GLINTFX_TEST(clip_shape_hard_corner_arc_half_pixel) { hard_corner_arc_half_pixel_each_side(); }
GLINTFX_TEST(clip_shape_smooth_straight_band) {
    smooth_straight_band_is_partial_only_on_the_band();
}
GLINTFX_TEST(clip_shape_smooth_corner_band) { smooth_corner_band_follows_the_arc(); }
GLINTFX_TEST(clip_shape_nan_point_fails_closed) { nan_point_fails_closed(); }
GLINTFX_TEST(clip_shape_elliptical_corner_on_arc) {
    elliptical_corner_point_on_the_arc_is_at_distance_zero();
}
GLINTFX_TEST(clip_shape_turned_rect_four_corners) { turned_rect_has_four_known_corner_points(); }
GLINTFX_TEST(clip_shape_radii_scale_every_corner) { radii_that_do_not_fit_scale_every_corner(); }
GLINTFX_TEST(clip_shape_zero_axis_is_square) { zero_axis_radius_makes_a_square_corner(); }
GLINTFX_TEST(clip_shape_bounds_thirty_degrees) { bounds_of_a_turned_rect_match_the_hand_value(); }
GLINTFX_TEST(clip_shape_smooth_bounds_grow_half_pixel) { smooth_bounds_grow_by_half_a_pixel(); }
GLINTFX_TEST(clip_shape_ninety_degree_direction) { ninety_degree_turn_lands_on_the_known_pixel(); }
GLINTFX_TEST(clip_shape_huge_rect_reduces_in_place) {
    huge_rect_reduces_with_its_visible_edge_in_place();
}
GLINTFX_TEST(clip_shape_turned_huge_is_refused) { turned_huge_shape_is_refused_by_the_reduction(); }
GLINTFX_TEST(clip_shape_turned_far_ends_reduce) { turned_far_ends_reduce_and_keep_every_pixel(); }
GLINTFX_TEST(clip_shape_big_corner_crossing_centre_is_outside) {
    big_corner_crossing_the_centre_line_is_outside();
}
GLINTFX_TEST(clip_shape_big_corners_match_ellipse_oracle) {
    big_corners_agree_with_the_ellipse_oracle_on_every_pixel();
}
GLINTFX_TEST(clip_shape_boundary_sweep_matches_dense_oracle) {
    boundary_sweep_matches_the_dense_oracle();
}
GLINTFX_TEST(clip_shape_named_elongated_points_match_oracle) {
    named_elongated_points_match_the_oracle();
}
GLINTFX_TEST(clip_shape_degenerate_shapes_match_oracle) { degenerate_shapes_match_the_oracle(); }
GLINTFX_TEST(clip_shape_directed_axis_points_match_oracle) {
    directed_axis_points_match_the_oracle();
}

// The radius ceiling is the same on every surface (leader, 28/12/2026): 65536 px is taken on a
// small surface, one pixel more is refused.
GLINTFX_TEST(clip_shape_radius_ceiling_does_not_depend_on_the_surface) {
    clip_shape s = plain_rect(0.0, 0.0, 2.0e5, 2.0e5, clip_shape_edge::hard);
    s.corners.top_left = radius(65536.0, 65536.0);
    clip_shape over = s;
    over.corners.top_left = radius(65537.0, 65537.0);
    GLINTFX_CHECK(clip_shape_reduce_for_surface(s, 100.0, 60.0));
    GLINTFX_CHECK(!clip_shape_reduce_for_surface(over, 100.0, 60.0));
}

// A circle that leaves by an edge of the surface keeps its radii (review of PR 380).
GLINTFX_TEST(clip_shape_circle_leaving_the_surface_is_not_refused) {
    clip_shape s = plain_rect(-900.0, 0.0, 1000.0, 1000.0, clip_shape_edge::hard);
    const clip_shape_radius r = radius(500.0, 500.0);
    s.corners = clip_shape_corners{r, r, r, r};
    GLINTFX_CHECK(clip_shape_reduce_for_surface(s, 800.0, 600.0));
    GLINTFX_CHECK(s.corners.top_left.rx == 500.0 && s.x + s.w == 100.0);
}

// A shape wholly beyond the surface is not refused: it becomes a shape of no area.
GLINTFX_TEST(clip_shape_wholly_outside_the_surface_has_no_area) {
    clip_shape s = plain_rect(-9.0e5, 10.0, 1000.0, 1000.0, clip_shape_edge::hard);
    const clip_shape_radius r = radius(500.0, 500.0);
    s.corners = clip_shape_corners{r, r, r, r};
    GLINTFX_CHECK(clip_shape_reduce_for_surface(s, 800.0, 600.0));
    GLINTFX_CHECK(s.w == 0.0 && s.h == 0.0);
}
