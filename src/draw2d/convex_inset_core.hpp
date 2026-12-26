// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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

// An outline read at one distance: the polygon, its per-edge data, and the distance inside.
template <class polygon> struct recessed_outline {
    const polygon &poly;
    const edge_cache &edges;
    double distance;

    recessed_outline(const polygon &p, const edge_cache &e, double d) noexcept
        : poly(p), edges(e), distance(d) {}
};

// The corner where the recessed lines of edges i and j meet (Cramer's rule). O(1).
template <class polygon>
[[nodiscard]] pixel_position_wide recessed(const recessed_outline<polygon> &o, std::size_t i,
                                           std::size_t j) noexcept {
    const edge_cache &e = o.edges;
    const double nix = e.nx[i];
    const double niy = e.ny[i];
    const double njx = e.nx[j];
    const double njy = e.ny[j];
    const double ci = e.c[i] - o.distance;
    const double cj = e.c[j] - o.distance;
    const double det = nix * njy - niy * njx;
    if (det == 0.0) {
        return o.poly.vertex(i);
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

// True when the point c lies in the half plane of edge j at the distance of the outline.
template <class polygon>
[[nodiscard]] bool inside_edge(const recessed_outline<polygon> &o, std::size_t j,
                               pixel_position_wide c) noexcept {
    return o.edges.nx[j] * c.x + o.edges.ny[j] * c.y <= o.edges.c[j] - o.distance;
}

// Where the corner of two consecutive lines stands against a third line. `parallel`: the corner
// does not exist, because the two lines are parallel (|det| <= 1e-12).
enum class corner : std::uint8_t { inside, outside, parallel };

// Whether the lines a and b meet at a corner: their normals are not parallel (|det| > 1e-12).
[[nodiscard]] inline bool corner_exists(const edge_cache &e, std::size_t a,
                                        std::size_t b) noexcept {
    return std::abs(e.nx[a] * e.ny[b] - e.ny[a] * e.nx[b]) > 1e-12;
}

template <class polygon>
[[nodiscard]] corner corner_state(const recessed_outline<polygon> &o, std::size_t a, std::size_t b,
                                  std::size_t j) noexcept {
    if (!corner_exists(o.edges, a, b)) {
        return corner::parallel;
    }
    return inside_edge(o, j, recessed(o, a, b)) ? corner::inside : corner::outside;
}

// The deque of the sweep: the storage, its two ends, and whether a parallel corner was met. The
// flag is sticky: once set, a later pop that finds a corner outside gives no area.
struct sweep_cursor {
    deque_storage &dq;
    std::size_t head = 0;
    std::size_t tail = 0;
    bool degenerate = false;

    explicit sweep_cursor(deque_storage &storage) noexcept : dq(storage) {}

    [[nodiscard]] std::size_t size() const noexcept { return tail - head; }
};

// Where the sweep starts (the line whose direction comes first in angular order) and how many
// lines the outline has. Zero-length edges bound nothing.
struct sweep_start {
    std::size_t first;
    std::size_t lines;
};

[[nodiscard]] inline bool is_zero_edge(const edge_cache &e, std::size_t j) noexcept {
    return e.nx[j] == 0.0 && e.ny[j] == 0.0;
}

[[nodiscard]] inline sweep_start find_sweep_start(const edge_cache &e) noexcept {
    sweep_start s{e.n, 0};
    double best = 5.0;
    for (std::size_t j = 0; j < e.n; ++j) {
        if (is_zero_edge(e, j)) {
            continue;
        }
        ++s.lines;
        const double pa = pseudo_angle(-e.sign * e.ny[j], e.sign * e.nx[j]);
        if (pa < best) {
            best = pa;
            s.first = j;
        }
    }
    return s;
}

// Two lines with the same direction: parallel (cross product zero) and pointing the same way.
[[nodiscard]] inline bool same_direction(const edge_cache &e, std::size_t a,
                                         std::size_t b) noexcept {
    const double cross = e.nx[a] * e.ny[b] - e.ny[a] * e.nx[b];
    const double dot = e.nx[a] * e.nx[b] + e.ny[a] * e.ny[b];
    return std::abs(cross) <= 1e-12 && dot > 0.0;
}

// Admits line j at the back of the sweep. False: j is no more restrictive than the back line, so
// it is skipped. True: j is admitted, and the back line is dropped when j is more restrictive.
[[nodiscard]] inline bool admit_at_back(const edge_cache &e, sweep_cursor &q,
                                        std::size_t j) noexcept {
    if (q.size() == 0) {
        return true;
    }
    const std::size_t back = q.dq[q.tail - 1];
    if (!same_direction(e, back, j)) {
        return true;
    }
    if (e.c[j] >= e.c[back]) {
        return false;
    }
    --q.tail;
    return true;
}

// Pops from the back while the last corner lies outside line j, while at least min_size lines
// remain. False: no area (a corner lies outside after a parallel corner was met).
template <class polygon>
[[nodiscard]] bool pop_back_outside(const recessed_outline<polygon> &o, sweep_cursor &q,
                                    std::size_t j, std::size_t min_size) noexcept {
    while (q.size() >= min_size) {
        const corner c = corner_state(o, q.dq[q.tail - 2], q.dq[q.tail - 1], j);
        if (c == corner::parallel) {
            q.degenerate = true;
            return true;
        }
        if (c == corner::inside) {
            return true;
        }
        if (q.degenerate) {
            return false;
        }
        --q.tail;
    }
    return true;
}

// The same as pop_back_outside, from the front.
template <class polygon>
[[nodiscard]] bool pop_front_outside(const recessed_outline<polygon> &o, sweep_cursor &q,
                                     std::size_t j, std::size_t min_size) noexcept {
    while (q.size() >= min_size) {
        const corner c = corner_state(o, q.dq[q.head], q.dq[q.head + 1], j);
        if (c == corner::parallel) {
            q.degenerate = true;
            return true;
        }
        if (c == corner::inside) {
            return true;
        }
        if (q.degenerate) {
            return false;
        }
        ++q.head;
    }
    return true;
}

// The sweep merges parallel lines only against the back, so a same-direction pair across the start
// of the sweep (last against first) is merged here, keeping the more restrictive line.
inline void merge_straddle(const edge_cache &e, sweep_cursor &q) noexcept {
    if (q.size() < 2) {
        return;
    }
    const std::size_t last = q.dq[q.tail - 1];
    const std::size_t first = q.dq[q.head];
    if (!same_direction(e, last, first)) {
        return;
    }
    if (e.c[last] >= e.c[first]) {
        --q.tail;
    } else {
        ++q.head;
    }
}

// What the sweep leaves: the lines still in the deque, from `head` to `tail` (exclusive, in cyclic
// angular order), and whether they bound a region with area.
struct sweep_result {
    std::size_t head;
    std::size_t tail;
    bool area;
};

// Whether the region at distance d has area, in O(n): the deque algorithm of the intersection of
// half planes. The edges of a convex outline are already in angular order, cyclically, so the sweep
// starts at the edge whose direction comes first and needs no sort. Zero-length edges bound
// nothing. Parallel edges with the same direction keep the more restrictive one. Anti-parallel
// consecutive edges (no corner between them) mean the region is empty or degenerate: no area.
// The deque of the result holds exactly the lines that bound the region (the kept edges).
template <class polygon>
[[nodiscard]] sweep_result has_area(const polygon &p, const edge_cache &e, double d,
                                    deque_storage &dq) noexcept {
    const recessed_outline<polygon> o{p, e, d};
    const sweep_start s = find_sweep_start(e);
    if (s.lines < 3) {
        return sweep_result{0, 0, false};
    }
    sweep_cursor q{dq};
    for (std::size_t step = 0; step < e.n; ++step) {
        const std::size_t j = (s.first + step) % e.n;
        if (is_zero_edge(e, j) || !admit_at_back(e, q, j)) {
            continue;
        }
        if (!pop_back_outside(o, q, j, 2) || !pop_front_outside(o, q, j, 2)) {
            return sweep_result{q.head, q.tail, false};
        }
        dq[q.tail++] = static_cast<std::uint32_t>(j);
    }
    merge_straddle(e, q);
    if (q.size() < 3) {
        return sweep_result{q.head, q.tail, false};
    }
    if (!pop_back_outside(o, q, dq[q.head], 3) || !pop_front_outside(o, q, dq[q.tail - 1], 3)) {
        return sweep_result{q.head, q.tail, false};
    }
    return sweep_result{q.head, q.tail, q.size() >= 3};
}

// Marks in `bits` exactly the lines that the sweep left in its deque, and returns how many. O(n).
[[nodiscard]] inline std::size_t mark_deque(const deque_storage &dq, const sweep_result &r,
                                            std::size_t n, kept_bits &bits) noexcept {
    const std::size_t words = (n + 63) / 64;
    for (std::size_t w = 0; w < words; ++w) {
        bits.words[w] = 0;
    }
    for (std::size_t k = r.head; k < r.tail; ++k) {
        const std::size_t i = dq[k];
        bits.words[i / 64] |= std::uint64_t{1} << (i % 64);
    }
    return r.tail - r.head;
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
        if (has_area(p, e, mid, dq).area) {
            lo = mid;
        } else {
            top = mid;
        }
    }
    return lo;
}

} // namespace glintfx::draw2d::inset_core
