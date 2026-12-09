// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>

#include "draw2d/quad_vertices.hpp"

// draw2d/convex_inset_core.hpp - R2D-EDGE-SMOOTHING, fatia E1: the half-plane arithmetic that the
// inset (convex_inset.cpp) and the fringe (convex_fringe.cpp) share. Internal, pure, no storage.
//
// A POLYGON here is any type with `size()` and `vertex(k)` giving the k-th point counter-clockwise
// (the fringe passes its normalised ring; the inset passes a span). `sign` is +1 for a
// counter-clockwise polygon and -1 for a clockwise one, so the outward normal is always right.
namespace glintfx::draw2d::inset_core {

// The span of raw points, read as a polygon.
struct span_polygon {
    std::span<const pixel_position_wide> points;

    [[nodiscard]] std::size_t size() const noexcept { return points.size(); }
    [[nodiscard]] pixel_position_wide vertex(std::size_t k) const noexcept { return points[k]; }
};

// Outward unit normal (dy, -dx) / |d| of edge i (vertex i to vertex i + 1), turned by `sign`.
// A zero-length edge has the zero normal, and bounds nothing.
template <class polygon>
[[nodiscard]] pixel_position_wide edge_normal(const polygon &p, std::size_t i,
                                              double sign) noexcept {
    const pixel_position_wide a = p.vertex(i);
    const pixel_position_wide b = p.vertex((i + 1) % p.size());
    const double len = std::hypot(b.x - a.x, b.y - a.y);
    if (len == 0.0) {
        return pixel_position_wide{0.0, 0.0};
    }
    return pixel_position_wide{sign * (b.y - a.y) / len, -sign * (b.x - a.x) / len};
}

// True when edge i bounds the region at distance d inside: its recessed line keeps a stretch of
// positive length inside every other recessed half plane `n_j . p <= n_j . v_j - d`.
template <class polygon>
[[nodiscard]] bool keeps_edge(const polygon &p, double sign, std::size_t i, double d) noexcept {
    const pixel_position_wide n_i = edge_normal(p, i, sign);
    if (n_i.x == 0.0 && n_i.y == 0.0) {
        return false;
    }
    const pixel_position_wide a = p.vertex(i);
    const pixel_position_wide b = p.vertex((i + 1) % p.size());
    const double len = std::hypot(b.x - a.x, b.y - a.y);
    const pixel_position_wide t{(b.x - a.x) / len, (b.y - a.y) / len};
    const pixel_position_wide q{a.x - d * n_i.x, a.y - d * n_i.y};
    double lo = -std::numeric_limits<double>::infinity();
    double hi = std::numeric_limits<double>::infinity();
    constexpr double parallel = 1e-12;
    for (std::size_t j = 0; j < p.size(); ++j) {
        const pixel_position_wide n_j = edge_normal(p, j, sign);
        if (j == i || (n_j.x == 0.0 && n_j.y == 0.0)) {
            continue;
        }
        const pixel_position_wide v_j = p.vertex(j);
        const double slope = n_j.x * t.x + n_j.y * t.y;
        const double bound = (n_j.x * v_j.x + n_j.y * v_j.y - d) - (n_j.x * q.x + n_j.y * q.y);
        if (std::abs(slope) < parallel) {
            if (bound < 0.0) {
                return false;
            }
        } else if (slope > 0.0) {
            hi = std::min(hi, bound / slope);
        } else {
            lo = std::max(lo, bound / slope);
        }
    }
    return hi > lo;
}

// The number of edges that bound the region at distance d. Three or more when it has an area.
template <class polygon>
[[nodiscard]] std::size_t kept_count(const polygon &p, double sign, double d) noexcept {
    std::size_t count = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        count += keeps_edge(p, sign, i, d) ? 1U : 0U;
    }
    return count;
}

// The corner where the recessed lines of edges i and j meet (Cramer's rule).
template <class polygon>
[[nodiscard]] pixel_position_wide recessed_corner(const polygon &p, double sign, std::size_t i,
                                                  std::size_t j, double d) noexcept {
    const pixel_position_wide n_i = edge_normal(p, i, sign);
    const pixel_position_wide n_j = edge_normal(p, j, sign);
    const pixel_position_wide v_i = p.vertex(i);
    const pixel_position_wide v_j = p.vertex(j);
    const double c_i = n_i.x * v_i.x + n_i.y * v_i.y - d;
    const double c_j = n_j.x * v_j.x + n_j.y * v_j.y - d;
    const double det = n_i.x * n_j.y - n_i.y * n_j.x;
    if (det == 0.0) {
        return v_i;
    }
    return pixel_position_wide{(c_i * n_j.y - c_j * n_i.y) / det,
                               (n_i.x * c_j - n_j.x * c_i) / det};
}

// The index of the s-th edge that bounds the region (s counted from 0), or p.size() if none.
template <class polygon>
[[nodiscard]] std::size_t kept_edge(const polygon &p, double sign, std::size_t s,
                                    double d) noexcept {
    std::size_t seen = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        if (keeps_edge(p, sign, i, d)) {
            if (seen == s) {
                return i;
            }
            ++seen;
        }
    }
    return p.size();
}

} // namespace glintfx::draw2d::inset_core
