// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

#include "draw2d/quad_vertices.hpp"

// draw2d/convex_inset_core.hpp - R2D-EDGE-SMOOTHING, fatia E1: the half-plane arithmetic that the
// inset (convex_inset.cpp) and the fringe (convex_fringe.cpp) share. Internal, pure, no allocation.
//
// A POLYGON here is any type with `size()` and `vertex(k)` giving the k-th point counter-clockwise
// (the fringe passes its normalised ring; the inset passes a span). `sign` is +1 for a
// counter-clockwise polygon and -1 for a clockwise one, so the outward normal is always right.
//
// COST (parecer-cto.md, F3 and the L5 addendum): the normals and the offsets of one outline are
// computed ONCE into an edge_cache, in O(n). Deciding whether a region has area (has_area) costs
// O(n) by the deque intersection of half planes, so the bisections run O(n) per step. The kept
// edges (mark_kept) cost O(n^2) and are marked only at the final distances the outline is written
// at.
namespace glintfx::draw2d::inset_core {

// The largest outline the inset and the fringe read. Their per-edge data sit on the stack, so
// nothing is allocated; a larger outline writes nothing (see convex_inset.hpp).
inline constexpr std::size_t k_max_outline = 1024;

// The span of raw points, read as a polygon.
struct span_polygon {
    std::span<const pixel_position_wide> points;

    [[nodiscard]] std::size_t size() const noexcept { return points.size(); }
    [[nodiscard]] pixel_position_wide vertex(std::size_t k) const noexcept { return points[k]; }
};

// The per-edge data of one outline: the unit outward normal of edge i (sign included; zero for a
// zero-length edge) and c_i = n_i . v_i, with v_i the first vertex of edge i. Not initialised: only
// the first `n` entries are ever read, and fill() writes them.
struct edge_cache {
    std::array<double, k_max_outline> nx;
    std::array<double, k_max_outline> ny;
    std::array<double, k_max_outline> c;
    std::size_t n;
    double sign;
};

// One bit per edge: set when the edge bounds the region at the distance last marked.
struct kept_bits {
    std::array<std::uint64_t, k_max_outline / 64> words;

    [[nodiscard]] bool test(std::size_t i) const noexcept {
        return ((words[i / 64] >> (i % 64)) & 1U) != 0U;
    }
};

// Fills `cache` for `p`, O(n). False when the outline is larger than k_max_outline.
template <class polygon>
[[nodiscard]] bool fill(const polygon &p, double sign, edge_cache &cache) noexcept {
    const std::size_t n = p.size();
    if (n > k_max_outline) {
        return false;
    }
    cache.n = n;
    cache.sign = sign;
    for (std::size_t i = 0; i < n; ++i) {
        const pixel_position_wide a = p.vertex(i);
        const pixel_position_wide b = p.vertex((i + 1) % n);
        const double len = std::hypot(b.x - a.x, b.y - a.y);
        if (len == 0.0) {
            cache.nx[i] = 0.0;
            cache.ny[i] = 0.0;
            cache.c[i] = 0.0;
            continue;
        }
        cache.nx[i] = sign * (b.y - a.y) / len;
        cache.ny[i] = -sign * (b.x - a.x) / len;
        cache.c[i] = cache.nx[i] * a.x + cache.ny[i] * a.y;
    }
    return true;
}

// True when edge i bounds the region at distance d inside: its recessed line keeps a stretch of
// positive length inside every other recessed half plane `n_j . p <= c_j - d`. O(n).
template <class polygon>
[[nodiscard]] bool keeps(const polygon &p, const edge_cache &e, std::size_t i, double d) noexcept {
    const double nxi = e.nx[i];
    const double nyi = e.ny[i];
    if (nxi == 0.0 && nyi == 0.0) {
        return false;
    }
    const pixel_position_wide a = p.vertex(i);
    // The direction of edge i, from its normal: t = sign * (-n_y, n_x).
    const double tx = -e.sign * nyi;
    const double ty = e.sign * nxi;
    const double qx = a.x - d * nxi;
    const double qy = a.y - d * nyi;
    double lo = -std::numeric_limits<double>::infinity();
    double hi = std::numeric_limits<double>::infinity();
    constexpr double parallel = 1e-12;
    for (std::size_t j = 0; j < e.n; ++j) {
        const double njx = e.nx[j];
        const double njy = e.ny[j];
        if (j == i || (njx == 0.0 && njy == 0.0)) {
            continue;
        }
        const double slope = njx * tx + njy * ty;
        const double bound = (e.c[j] - d) - (njx * qx + njy * qy);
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

// Marks in `bits` the edges that bound the region at distance d, and returns how many. O(n^2).
template <class polygon>
std::size_t mark_kept(const polygon &p, const edge_cache &e, double d, kept_bits &bits) noexcept {
    const std::size_t words = (e.n + 63) / 64;
    for (std::size_t w = 0; w < words; ++w) {
        bits.words[w] = 0;
    }
    std::size_t count = 0;
    for (std::size_t i = 0; i < e.n; ++i) {
        if (keeps(p, e, i, d)) {
            bits.words[i / 64] |= std::uint64_t{1} << (i % 64);
            ++count;
        }
    }
    return count;
}

// The corner where the recessed lines of edges i and j meet (Cramer's rule). O(1).
template <class polygon>
[[nodiscard]] pixel_position_wide recessed(const polygon &p, const edge_cache &e, std::size_t i,
                                           std::size_t j, double d) noexcept {
    const double nix = e.nx[i];
    const double niy = e.ny[i];
    const double njx = e.nx[j];
    const double njy = e.ny[j];
    const double ci = e.c[i] - d;
    const double cj = e.c[j] - d;
    const double det = nix * njy - niy * njx;
    if (det == 0.0) {
        return p.vertex(i);
    }
    return pixel_position_wide{(ci * njy - cj * niy) / det, (nix * cj - njx * ci) / det};
}

// The index storage of has_area: one slot per edge, the deque of the half-plane intersection.
using deque_storage = std::array<std::uint32_t, k_max_outline>;

// Pseudo-angle of the direction (x, y): grows with the angle from 0 at (1, 0) around to 4 at the
// same direction, with no trigonometry. Used only to find where the edges start in angular order.
[[nodiscard]] inline double pseudo_angle(double x, double y) noexcept {
    const double q = x / (std::abs(x) + std::abs(y));
    return y >= 0.0 ? 1.0 - q : 3.0 + q;
}

// True when the point (x, y) lies in the half plane of edge j at distance d: n_j . p <= c_j - d.
inline bool inside_edge(const edge_cache &e, std::size_t j, double d, double x, double y) noexcept {
    return e.nx[j] * x + e.ny[j] * y <= e.c[j] - d;
}

// The corner of two consecutive edges a and b at distance d, and whether it lies outside edge j.
// `degenerate` is set when a and b are parallel, so the corner does not exist.
template <class polygon>
[[nodiscard]] bool corner_outside(const polygon &p, const edge_cache &e, std::size_t a,
                                  std::size_t b, std::size_t j, double d,
                                  bool &degenerate) noexcept {
    const double det = e.nx[a] * e.ny[b] - e.ny[a] * e.nx[b];
    if (std::abs(det) <= 1e-12) {
        degenerate = true;
        return false;
    }
    const pixel_position_wide corner = recessed(p, e, a, b, d);
    return !inside_edge(e, j, d, corner.x, corner.y);
}

// Whether the region at distance d has area, in O(n): the deque algorithm of the intersection of
// half planes. The edges of a convex outline are already in angular order, cyclically, so the sweep
// starts at the edge whose direction comes first and needs no sort. Zero-length edges bound
// nothing. Parallel edges with the same direction keep the more restrictive one. Anti-parallel
// consecutive edges (no corner between them) mean the region is empty or degenerate: no area.
template <class polygon>
[[nodiscard]] bool has_area(const polygon &p, const edge_cache &e, double d,
                            deque_storage &dq) noexcept {
    std::size_t lines = 0;
    std::size_t start = e.n;
    double best = 5.0;
    for (std::size_t j = 0; j < e.n; ++j) {
        if (e.nx[j] == 0.0 && e.ny[j] == 0.0) {
            continue;
        }
        ++lines;
        const double pa = pseudo_angle(-e.sign * e.ny[j], e.sign * e.nx[j]);
        if (pa < best) {
            best = pa;
            start = j;
        }
    }
    if (lines < 3) {
        return false;
    }
    std::size_t head = 0;
    std::size_t tail = 0;
    bool degenerate = false;
    for (std::size_t s = 0; s < e.n; ++s) {
        const std::size_t j = (start + s) % e.n;
        if (e.nx[j] == 0.0 && e.ny[j] == 0.0) {
            continue;
        }
        if (tail > head) {
            const std::size_t back = dq[tail - 1];
            const double cross = e.nx[back] * e.ny[j] - e.ny[back] * e.nx[j];
            const double dot = e.nx[back] * e.nx[j] + e.ny[back] * e.ny[j];
            if (std::abs(cross) <= 1e-12 && dot > 0.0) {
                if (e.c[j] >= e.c[back]) {
                    continue; // j is no more restrictive than the edge already in the deque
                }
                --tail; // j is more restrictive: the edge in the deque is dropped
            }
        }
        while (tail - head >= 2 &&
               corner_outside(p, e, dq[tail - 2], dq[tail - 1], j, d, degenerate)) {
            if (degenerate) {
                return false;
            }
            --tail;
        }
        while (tail - head >= 2 && corner_outside(p, e, dq[head], dq[head + 1], j, d, degenerate)) {
            if (degenerate) {
                return false;
            }
            ++head;
        }
        dq[tail++] = static_cast<std::uint32_t>(j);
    }
    // The sweep merges parallel edges only against the back: a pair that straddles the start of the
    // sweep (last against first) is merged here, keeping the more restrictive edge.
    if (tail - head >= 2) {
        const std::size_t last = dq[tail - 1];
        const std::size_t first = dq[head];
        const double cross = e.nx[last] * e.ny[first] - e.ny[last] * e.nx[first];
        const double dot = e.nx[last] * e.nx[first] + e.ny[last] * e.ny[first];
        if (std::abs(cross) <= 1e-12 && dot > 0.0) {
            if (e.c[last] >= e.c[first]) {
                --tail;
            } else {
                ++head;
            }
        }
    }
    while (tail - head >= 3 &&
           corner_outside(p, e, dq[tail - 2], dq[tail - 1], dq[head], d, degenerate)) {
        if (degenerate) {
            return false;
        }
        --tail;
    }
    while (tail - head >= 3 &&
           corner_outside(p, e, dq[head], dq[head + 1], dq[tail - 1], d, degenerate)) {
        if (degenerate) {
            return false;
        }
        ++head;
    }
    return tail - head >= 3;
}

// The largest distance in [0, hi] at which the region has area, found by `steps` bisections, each
// decided in O(n) by has_area. Always terminates: the step count is fixed, so no comparison of
// doubles can loop.
template <class polygon>
[[nodiscard]] double bisect_radius(const polygon &p, const edge_cache &e, double hi,
                                   std::size_t steps) noexcept {
    deque_storage dq{};
    double lo = 0.0;
    double top = hi;
    for (std::size_t s = 0; s < steps; ++s) {
        const double mid = 0.5 * (lo + top);
        if (has_area(p, e, mid, dq)) {
            lo = mid;
        } else {
            top = mid;
        }
    }
    return lo;
}

} // namespace glintfx::draw2d::inset_core
