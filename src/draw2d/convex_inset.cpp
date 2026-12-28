// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/convex_inset.hpp"

#include <cmath>
#include <cstdint>
#include <numbers>

#include "draw2d/convex_inset_core.hpp"

// draw2d/convex_inset.cpp - R2D-EDGE-SMOOTHING, fatia E1: the inset by intersection of half planes
// (convex_inset.hpp). The arithmetic is in convex_inset_core.hpp. The corners of the inset are the
// intersections of consecutive kept edges. O(n^2) in time: each edge is tested once (O(n) each),
// and the corners are then read from the marked bits in O(1) each. No allocation: the per-edge
// data sit on the stack (k_max_outline entries).
namespace glintfx::draw2d {
namespace {

using point = pixel_position_wide;
using inset_core::span_polygon;

// Steps of the bisection of convex_inscribed_radius. The interval is at most sqrt(A / pi), about
// 1.2e6 px for a 2e6 px square, and 80 halvings reach a gap of 1e-18 px: the count is fixed, so the
// search always ends (parecer-cto.md, F1).
constexpr std::size_t k_radius_steps = 80;

// Twice the signed area, the shoelace sum measured from the first vertex: the same area, but the
// terms stay small when the outline lies far from the origin (at 4e6 px the origin-based terms
// cancel to zero in double precision). O(n).
[[nodiscard]] double twice_area(const span_polygon &poly) noexcept {
    double sum = 0.0;
    const std::size_t n = poly.size();
    const point o = poly.vertex(0);
    for (std::size_t i = 0; i < n; ++i) {
        const point a = poly.vertex(i);
        const point b = poly.vertex((i + 1) % n);
        const double ax = a.x - o.x;
        const double ay = a.y - o.y;
        const double bx = b.x - o.x;
        const double by = b.y - o.y;
        sum += ax * by - bx * ay;
    }
    return sum;
}

// One pass over the kept edges: the corner between each kept edge and the kept edge before it, and
// the closing corner between the last kept edge and the first one. Returns how many corners it
// wrote.
[[nodiscard]] std::size_t
write_inset_corners(const inset_core::recessed_outline<span_polygon> &at_distance,
                    const inset_core::kept_bits &kept, std::span<point> out) noexcept {
    const std::size_t n = at_distance.poly.size();
    std::size_t written = 0;
    std::size_t first = n;
    std::size_t prev = n;
    for (std::size_t i = 0; i < n; ++i) {
        if (!kept.test(i)) {
            continue;
        }
        if (prev == n) {
            first = i;
        } else {
            out[written++] = inset_core::recessed(at_distance, prev, i);
        }
        prev = i;
    }
    out[written++] = inset_core::recessed(at_distance, prev, first);
    return written;
}

} // namespace

std::size_t write_convex_inset(std::span<const point> outline, double distance,
                               std::span<point> out) noexcept {
    if (outline.size() < 3 || out.size() < outline.size()) {
        return 0;
    }
    const span_polygon poly{outline};
    const double area2 = twice_area(poly);
    if (!(area2 != 0.0)) {
        return 0;
    }
    const double sign = area2 > 0.0 ? 1.0 : -1.0;
    inset_core::edge_cache cache;
    if (!inset_core::fill(poly, sign, cache)) {
        return 0;
    }
    inset_core::kept_bits kept{};
    const std::size_t m = inset_core::mark_kept(poly, cache, distance, kept);
    if (m < 3) {
        return 0;
    }
    const inset_core::recessed_outline at_distance{poly, cache, distance};
    const std::size_t written = write_inset_corners(at_distance, kept, out);
    const double inset_area2 = twice_area(span_polygon{out.first(written)});
    return inset_area2 != 0.0 ? written : 0;
}

double convex_inscribed_radius(std::span<const point> outline) noexcept {
    if (outline.size() < 3) {
        return 0.0;
    }
    const span_polygon poly{outline};
    const double area2 = twice_area(poly);
    if (!(area2 != 0.0)) {
        return 0.0;
    }
    const double sign = area2 > 0.0 ? 1.0 : -1.0;
    inset_core::edge_cache cache;
    if (!inset_core::fill(poly, sign, cache)) {
        return 0.0;
    }
    // The inscribed circle has area at most the area of the outline, so r <= sqrt(A / pi).
    const double upper = std::sqrt(std::abs(area2) / (2.0 * std::numbers::pi));
    return inset_core::bisect_radius(poly, cache, upper, k_radius_steps);
}

} // namespace glintfx::draw2d
