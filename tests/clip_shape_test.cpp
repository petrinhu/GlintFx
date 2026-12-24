// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cmath>
#include <cstdint>
#include <limits>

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
    GLINTFX_CHECK(near(f.corners.top_left.rx, 60.0 * scale));
    GLINTFX_CHECK(near(f.corners.top_right.rx, 60.0 * scale));
    GLINTFX_CHECK(near(f.corners.top_left.ry, 10.0 * scale));
    GLINTFX_CHECK(near(f.corners.bottom_left.rx, 10.0 * scale));
    GLINTFX_CHECK(near(f.corners.bottom_right.ry, 10.0 * scale));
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
// After reduction the right edge is at 100 + 102 = 202 (bound = max(100, 60) + 2 = 102), so the
// rectangle is [30.25, 202). Columns 31..99 are inside (69 columns), columns 0..29 are outside,
// and column 30 is the band: its centre 30.5 is 0.25 px inside the left edge, smooth coverage 0.75.
void huge_rect_reduces_with_its_visible_edge_in_place() {
    clip_shape s = plain_rect(30.25, 0.0, 1e30, 60.0, clip_shape_edge::smooth);
    GLINTFX_CHECK(clip_shape_reduce_for_surface(s, 100.0, 60.0));
    GLINTFX_CHECK(near(s.x, 30.25));
    GLINTFX_CHECK(near(s.x + s.w, 202.0));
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

} // namespace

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
