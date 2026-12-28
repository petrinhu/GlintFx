// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <print>
#include <vector>

#include "draw2d/convex_inset.hpp"
#include "draw2d/quad_vertices.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// convex_inset_test.cpp - R2D-EDGE-SMOOTHING, fatia E1: the inset of a closed convex outline and
// its inscribed radius (auditoria-api-edge-smoothing.md, §2.2, §2.3 and §5a). Every expected value
// is written here by hand, or computed here by a closed formula (std::sqrt, std::sin, std::cos);
// none comes from the library. Tolerance 1e-12, the house ruler (stroke_geometry_test.cpp:51).
// Vertices are compared as SETS: the order in which the inset lists them is the library's choice.

using glintfx::draw2d::convex_inscribed_radius;
using glintfx::draw2d::pixel_position_wide;
using glintfx::draw2d::write_convex_inset;

namespace {

constexpr double k_tolerance = 1e-12;

using point = pixel_position_wide;

[[nodiscard]] bool near(double a, double b) { return std::abs(a - b) <= k_tolerance; }

[[nodiscard]] bool same(const point &a, const point &b) { return near(a.x, b.x) && near(a.y, b.y); }

[[nodiscard]] bool has_point(const std::vector<point> &set, const point &want) {
    return std::ranges::any_of(set, [&](const point &p) { return same(p, want); });
}

// The inset of `outline` at `distance`, as a list of points (empty for no area).
[[nodiscard]] std::vector<point> inset_of(const std::vector<point> &outline, double distance) {
    std::vector<point> out(outline.size());
    const std::size_t count = write_convex_inset(outline, distance, out);
    out.resize(count);
    return out;
}

// Same points, each in the other list once, and of the same size.
[[nodiscard]] bool same_points(const std::vector<point> &got, const std::vector<point> &want) {
    if (got.size() != want.size()) {
        return false;
    }
    return std::ranges::all_of(want, [&](const point &w) { return has_point(got, w); });
}

// The square 0..10 and the clipped square of the fringe test, case 3.
[[nodiscard]] std::vector<point> square_10() {
    return {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
}

[[nodiscard]] std::vector<point> clipped_square() {
    return {{0.0, 0.0}, {10.0, 0.0}, {10.0, 9.9}, {9.9, 10.0}, {0.0, 10.0}};
}

[[nodiscard]] std::vector<point> equilateral_h_1_2() {
    // Incentre at the origin, vertices 0.8 away at 90, 210 and 330 degrees (counter-clockwise).
    const double s3 = std::sqrt(3.0);
    return {{0.0, 0.8}, {-0.4 * s3, -0.4}, {0.4 * s3, -0.4}};
}

} // namespace

GLINTFX_TEST(inset_of_the_square_at_half_a_pixel_is_the_square_inside) {
    const std::vector<point> got = inset_of(square_10(), 0.5);
    const std::vector<point> want = {{0.5, 0.5}, {9.5, 0.5}, {9.5, 9.5}, {0.5, 9.5}};
    GLINTFX_CHECK(same_points(got, want));
    std::println("convex_inset: 1 outline, 4 vertices checked");
}

GLINTFX_TEST(inset_of_the_clipped_square_drops_the_short_edge) {
    const std::vector<point> got = inset_of(clipped_square(), 0.5);
    const std::vector<point> want = {{0.5, 0.5}, {9.5, 0.5}, {9.5, 9.5}, {0.5, 9.5}};
    GLINTFX_CHECK(same_points(got, want));
    std::println("convex_inset: 1 outline, 4 vertices checked (short edge dropped)");
}

GLINTFX_TEST(inset_of_a_thin_triangle_at_half_a_pixel_is_empty) {
    const std::vector<point> got = inset_of(equilateral_h_1_2(), 0.5);
    GLINTFX_CHECK(got.empty());
    std::println("convex_inset: 1 outline, empty region checked");
}

GLINTFX_TEST(inscribed_radius_of_the_thin_triangle_is_point_four) {
    const double r = convex_inscribed_radius(equilateral_h_1_2());
    GLINTFX_CHECK(near(r, 0.4));
    std::println("convex_inset: inscribed radius of the triangle checked");
}

GLINTFX_TEST(inscribed_radius_of_the_sharp_spike_is_two_area_over_perimeter) {
    // Triangle A=(0,0), B=20(cos 5, -sin 5), C=20(cos 5, sin 5). It is tangential, so its inscribed
    // radius is 2 * area / perimeter. Area = 1/2 |BC| * (x of A to BC) = 400 sin 5 cos 5;
    // perimeter = 20 + 20 + 40 sin 5.
    const double c5 = std::cos(std::numbers::pi / 36.0);
    const double s5 = std::sin(std::numbers::pi / 36.0);
    const std::vector<point> spike = {{0.0, 0.0}, {20.0 * c5, -20.0 * s5}, {20.0 * c5, 20.0 * s5}};
    const double area = 400.0 * s5 * c5;
    const double perimeter = 40.0 + 40.0 * s5;
    const double r = convex_inscribed_radius(spike);
    GLINTFX_CHECK(near(r, 2.0 * area / perimeter));
    GLINTFX_CHECK(std::abs(r - 1.5972704815) < 1e-9);
    std::println("convex_inset: inscribed radius of the spike checked (2 cases)");
}

GLINTFX_TEST(inset_of_an_outline_of_zero_area_writes_nothing) {
    const std::vector<point> flat = {{0.0, 0.0}, {5.0, 0.0}, {10.0, 0.0}};
    GLINTFX_CHECK(inset_of(flat, 0.5).empty());
    GLINTFX_CHECK(near(convex_inscribed_radius(flat), 0.0));
    std::println("convex_inset: zero-area outline checked");
}

namespace {

// The axis-aligned square of side `side` from the origin, counter-clockwise.
[[nodiscard]] std::vector<point> square_of_side(double side) {
    return {{0.0, 0.0}, {side, 0.0}, {side, side}, {0.0, side}};
}

} // namespace

// R2D-EDGE-SMOOTHING E1, round 2 (parecer-cto.md, F1 and L6): the bisection used to stop on an
// absolute 1e-14, which is below the spacing of doubles above 64 px, so it never ended. These
// cases were RED (timeout) before the fix.
GLINTFX_TEST(inscribed_radius_of_the_200_square_is_100_and_it_terminates) {
    const double r = convex_inscribed_radius(square_of_side(200.0));
    GLINTFX_CHECK(std::abs(r - 100.0) <= 1e-12);
    std::println("convex_inset: 200 px square terminates with radius {}", r);
}

GLINTFX_TEST(inscribed_radius_of_the_2e6_square_is_1e6_to_relative_1e_12) {
    const double r = convex_inscribed_radius(square_of_side(2.0e6));
    GLINTFX_CHECK(std::abs(r - 1.0e6) <= 1.0e6 * 1e-12);
    std::println("convex_inset: 2e6 px square terminates with radius {}", r);
}

GLINTFX_TEST(inscribed_radius_terminates_for_large_radii_and_is_exact_for_squares) {
    // Radii 64, 100, 1000: each is half the side, to a relative 1e-12.
    for (const double side : {128.0, 200.0, 2000.0}) {
        const double r = convex_inscribed_radius(square_of_side(side));
        GLINTFX_CHECK(std::abs(r - 0.5 * side) <= 0.5 * side * 1e-12);
    }
    std::println("convex_inset: radii 64, 100 and 1000 terminate and match");
}

// R2D-EDGE-SMOOTHING E1, round 3 fix (review of commit d7efd342): the area was measured before the
// size guard, so an empty outline read vertex(0) out of bounds. An empty outline must give the same
// result as one with fewer than three points. RED before the fix (read out of bounds, or a crash).
GLINTFX_TEST(empty_outline_gives_the_same_as_a_short_one) {
    const std::vector<point> none;
    const std::vector<point> two = {{0.0, 0.0}, {1.0, 0.0}};
    std::vector<point> out(8);
    GLINTFX_CHECK(write_convex_inset(none, 0.5, out) == write_convex_inset(two, 0.5, out));
    GLINTFX_CHECK(write_convex_inset(none, 0.5, out) == 0);
    GLINTFX_CHECK(convex_inscribed_radius(none) == convex_inscribed_radius(two));
    GLINTFX_CHECK(convex_inscribed_radius(none) == 0.0);
    std::println("convex_inset: empty outline gives the short-outline result, checked");
}

// R2D-EDGE-SMOOTHING E1, round 3 (parecer-cto-r3.md, N1): the area of an outline is measured from
// its first vertex. A square of radius 0.02 px centred at (4e6; 2.8e6) has the inscribed radius R
// cos(pi / 4), a closed formula. A sum measured from the origin cancels to zero there, and the
// radius comes back as 0. Tolerance 1e-6 px: the coordinates are 4e6 px, rounded to about 1e-9 px.
GLINTFX_TEST(inscribed_radius_of_a_square_four_million_px_away_is_not_lost) {
    constexpr double radius = 0.02;
    const point centre{4.0e6, 2.8e6};
    std::vector<point> square;
    for (std::size_t k = 0; k < 4; ++k) {
        const double angle = 2.0 * std::numbers::pi * static_cast<double>(k) / 4.0;
        square.push_back(
            point{centre.x + radius * std::cos(angle), centre.y + radius * std::sin(angle)});
    }
    const double expected = radius * std::cos(std::numbers::pi / 4.0);
    GLINTFX_CHECK(std::abs(convex_inscribed_radius(square) - expected) <= 1e-6);
    std::println("convex_inset: inscribed radius of the far square is kept, checked");
}
