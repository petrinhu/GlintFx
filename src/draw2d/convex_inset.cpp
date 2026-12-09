// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/convex_inset.hpp"

#include <cmath>
#include <numbers>

#include "draw2d/convex_inset_core.hpp"

// draw2d/convex_inset.cpp - R2D-EDGE-SMOOTHING, fatia E1: the inset by intersection of half planes
// (convex_inset.hpp). The arithmetic is in convex_inset_core.hpp. The corners of the inset are the
// intersections of consecutive kept edges. O(n^2) in time and O(1) in storage: the outline is never
// copied, so the deque of half-plane intersection (which needs a scratch array) is not used. That
// is a deviation from the order, declared in the report.
namespace glintfx::draw2d {
namespace {

using point = pixel_position_wide;
using inset_core::span_polygon;

[[nodiscard]] double twice_area(const span_polygon &poly) noexcept {
    double sum = 0.0;
    const std::size_t n = poly.size();
    for (std::size_t i = 0; i < n; ++i) {
        const point a = poly.vertex(i);
        const point b = poly.vertex((i + 1) % n);
        sum += a.x * b.y - b.x * a.y;
    }
    return sum;
}

} // namespace

std::size_t write_convex_inset(std::span<const point> outline, double distance,
                               std::span<point> out) noexcept {
    const span_polygon poly{outline};
    const double area2 = twice_area(poly);
    if (outline.size() < 3 || !(area2 != 0.0) || out.size() < outline.size()) {
        return 0;
    }
    const double sign = area2 > 0.0 ? 1.0 : -1.0;
    const std::size_t m = inset_core::kept_count(poly, sign, distance);
    if (m < 3) {
        return 0;
    }
    std::size_t written = 0;
    for (std::size_t s = 0; s < m; ++s) {
        const std::size_t i = inset_core::kept_edge(poly, sign, s, distance);
        const std::size_t next = inset_core::kept_edge(poly, sign, (s + 1) % m, distance);
        out[written++] = inset_core::recessed_corner(poly, sign, i, next, distance);
    }
    const double inset_area2 = twice_area(span_polygon{out.first(written)});
    return inset_area2 != 0.0 ? written : 0;
}

double convex_inscribed_radius(std::span<const point> outline) noexcept {
    const span_polygon poly{outline};
    const double area2 = twice_area(poly);
    if (outline.size() < 3 || !(area2 != 0.0)) {
        return 0.0;
    }
    const double sign = area2 > 0.0 ? 1.0 : -1.0;
    double lo = 0.0;
    double hi = std::sqrt(std::abs(area2) / (2.0 * std::numbers::pi));
    while (hi - lo > 1e-14) {
        const double mid = 0.5 * (lo + hi);
        if (inset_core::kept_count(poly, sign, mid) >= 3) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return lo;
}

} // namespace glintfx::draw2d
