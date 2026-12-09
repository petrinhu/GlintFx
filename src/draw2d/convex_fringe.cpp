// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/convex_fringe.hpp"

#include <cmath>

#include "draw2d/convex_inset.hpp"
#include "draw2d/convex_inset_core.hpp"

// draw2d/convex_fringe.cpp - R2D-EDGE-SMOOTHING, fatia E1: the band of a closed convex outline
// (convex_fringe.hpp, auditoria §2.1 to §2.3).
//   - The outline is read counter-clockwise without repeated points (the ring), so the band and its
//     diagonals do not depend on the order the corners were given in.
//   - The interior is the inset of the outline at h (or, for a thin shape with r < h, at r): its
//     vertices are merged into clusters (a point or a segment, when the inset collapses), with
//     coverage 1 (or r / h for a thin shape).
//   - The exterior is the outline pushed out by h (for a thin shape, grown first by h - r): a mitre
//     per corner when the turn is at most 90 degrees, else a chamfer, two vertices and a triangle.
//   - Each edge is the quadrilateral (interior start, interior end, exterior end, exterior start);
//     when the two interior ends are one cluster the quadrilateral is one triangle.
namespace glintfx::draw2d {
namespace {

using point = pixel_position_wide;

constexpr double k_h = 0.5;
constexpr double k_same = 1e-9;
constexpr double k_fine_margin = 1e-13;

// The outline, counter-clockwise and without repeated points, read through indices.
struct ring {
    std::span<const point> points;
    bool reversed = false;
    std::size_t count = 0; // the kept points (no repeats)
    bool has_repeats = false;

    [[nodiscard]] point raw_at(std::size_t k) const noexcept {
        return reversed ? points[points.size() - 1 - k] : points[k];
    }
    [[nodiscard]] bool kept(std::size_t k) const noexcept {
        const std::size_t n = points.size();
        const point a = raw_at(k);
        const point b = raw_at((k + n - 1) % n);
        return !(a.x == b.x && a.y == b.y);
    }
    [[nodiscard]] std::size_t size() const noexcept { return count; }
    [[nodiscard]] point vertex(std::size_t c) const noexcept {
        if (!has_repeats) {
            return raw_at(c);
        }
        std::size_t seen = 0;
        for (std::size_t k = 0; k < points.size(); ++k) {
            if (kept(k)) {
                if (seen == c) {
                    return raw_at(k);
                }
                ++seen;
            }
        }
        return point{};
    }
};

[[nodiscard]] ring make_ring(std::span<const point> outline, bool reversed) noexcept {
    ring r{.points = outline, .reversed = reversed};
    for (std::size_t k = 0; k < outline.size(); ++k) {
        r.count += r.kept(k) ? 1U : 0U;
    }
    r.has_repeats = r.count != outline.size();
    return r;
}

// Everything the writers share: the ring, the distance of the interior, the growth of the outline,
// the edges bounding the interior, and the clusters of its vertices.
struct band {
    ring poly;
    double t = k_h;
    double growth = 0.0;
    double coverage = 1.0;
    std::size_t m = 0;
    std::size_t clusters = 0;
    bool merge = false; // thin shapes only: coincident interior vertices share one cluster
};

[[nodiscard]] point unit_normal(const ring &poly, std::size_t i) noexcept {
    return inset_core::edge_normal(poly, i, 1.0);
}

[[nodiscard]] std::size_t previous(std::size_t k, std::size_t n) noexcept {
    return (k + n - 1) % n;
}

// The mitre direction (n_a + n_b) / (1 + n_a . n_b) at corner k; the offset is h times it.
[[nodiscard]] point mitre_direction(const ring &poly, std::size_t k) noexcept {
    const std::size_t n = poly.size();
    const point n_a = unit_normal(poly, previous(k, n));
    const point n_b = unit_normal(poly, k);
    const double scale = 1.0 / (1.0 + n_a.x * n_b.x + n_a.y * n_b.y);
    return point{scale * (n_a.x + n_b.x), scale * (n_a.y + n_b.y)};
}

[[nodiscard]] bool corner_is_mitre(const ring &poly, std::size_t k) noexcept {
    const std::size_t n = poly.size();
    const point n_a = unit_normal(poly, previous(k, n));
    const point n_b = unit_normal(poly, k);
    return n_a.x * n_b.x + n_a.y * n_b.y >= 0.0;
}

// The corner k of the outline, grown by `growth` along its mitre direction.
[[nodiscard]] point grown_corner(const band &b, std::size_t k) noexcept {
    const point v = b.poly.vertex(k);
    const point d = mitre_direction(b.poly, k);
    return point{v.x + b.growth * d.x, v.y + b.growth * d.y};
}

// Index of the first exterior vertex of corner k: the clusters come first, then one per mitre and
// two per chamfer, in corner order.
[[nodiscard]] std::size_t exterior_base(const band &b, std::size_t k) noexcept {
    std::size_t base = b.clusters;
    for (std::size_t j = 0; j < k; ++j) {
        base += corner_is_mitre(b.poly, j) ? 1U : 2U;
    }
    return base;
}

// The interior vertex between the j-th and the (j + 1)-th kept edge.
[[nodiscard]] point interior_corner(const band &b, std::size_t j) noexcept {
    const std::size_t i = inset_core::kept_edge(b.poly, 1.0, j, b.t);
    const std::size_t k = inset_core::kept_edge(b.poly, 1.0, (j + 1) % b.m, b.t);
    return inset_core::recessed_corner(b.poly, 1.0, i, k, b.t);
}

[[nodiscard]] double twice_area_of(std::span<const point> outline) noexcept {
    double sum = 0.0;
    const std::size_t n = outline.size();
    for (std::size_t i = 0; i < n; ++i) {
        const point a = outline[i];
        const point b = outline[(i + 1) % n];
        sum += a.x * b.y - b.x * a.y;
    }
    return sum;
}

[[nodiscard]] bool same_point(const point &a, const point &b) noexcept {
    return std::abs(a.x - b.x) <= k_same && std::abs(a.y - b.y) <= k_same;
}

// The first interior vertex that coincides with vertex j.
[[nodiscard]] std::size_t representative(const band &b, std::size_t j) noexcept {
    const point pj = interior_corner(b, j);
    for (std::size_t i = 0; i < j; ++i) {
        if (same_point(interior_corner(b, i), pj)) {
            return i;
        }
    }
    return j;
}

// The cluster of interior vertex j: the number of distinct representatives before its own.
[[nodiscard]] std::size_t cluster_of(const band &b, std::size_t j) noexcept {
    if (!b.merge) {
        return j;
    }
    const std::size_t rep = representative(b, j);
    std::size_t id = 0;
    for (std::size_t i = 0; i < rep; ++i) {
        id += representative(b, i) == i ? 1U : 0U;
    }
    return id;
}

// The mean of the interior vertices of cluster c.
[[nodiscard]] point cluster_point(const band &b, std::size_t c) noexcept {
    if (!b.merge) {
        return interior_corner(b, c);
    }
    point sum{};
    std::size_t count = 0;
    for (std::size_t i = 0; i < b.m; ++i) {
        if (cluster_of(b, i) == c) {
            const point p = interior_corner(b, i);
            sum.x += p.x;
            sum.y += p.y;
            ++count;
        }
    }
    return count == 0
               ? sum
               : point{sum.x / static_cast<double>(count), sum.y / static_cast<double>(count)};
}

// The interior vertex where edge e starts and where it ends. A kept edge is one of the interior's
// edges; an edge that vanished from it sits at the vertex of the kept edges around it.
[[nodiscard]] std::size_t kept_before(const band &b, std::size_t e) noexcept {
    std::size_t count = 0;
    for (std::size_t i = 0; i < e; ++i) {
        count += inset_core::keeps_edge(b.poly, 1.0, i, b.t) ? 1U : 0U;
    }
    return count;
}

[[nodiscard]] std::size_t start_interior(const band &b, std::size_t e) noexcept {
    return (kept_before(b, e) + b.m - 1) % b.m;
}

[[nodiscard]] std::size_t end_interior(const band &b, std::size_t e) noexcept {
    const std::size_t before = kept_before(b, e);
    if (inset_core::keeps_edge(b.poly, 1.0, e, b.t)) {
        return before;
    }
    return (before + b.m - 1) % b.m;
}

void write_triangle(std::span<std::uint32_t> indices, std::size_t &at, std::size_t a, std::size_t b,
                    std::size_t c) noexcept {
    indices[at] = static_cast<std::uint32_t>(a);
    indices[at + 1] = static_cast<std::uint32_t>(b);
    indices[at + 2] = static_cast<std::uint32_t>(c);
    at += 3;
}

void write_interior(const band &b, std::span<fringe_vertex> vertices) noexcept {
    for (std::size_t c = 0; c < b.clusters; ++c) {
        vertices[c] = fringe_vertex{cluster_point(b, c), b.coverage};
    }
}

void write_exterior(const band &b, std::span<fringe_vertex> vertices) noexcept {
    const std::size_t n = b.poly.size();
    for (std::size_t k = 0; k < n; ++k) {
        const point g = grown_corner(b, k);
        const std::size_t base = exterior_base(b, k);
        if (corner_is_mitre(b.poly, k)) {
            const point d = mitre_direction(b.poly, k);
            vertices[base] = fringe_vertex{point{g.x + k_h * d.x, g.y + k_h * d.y}, 0.0};
        } else {
            const point n_a = unit_normal(b.poly, previous(k, n));
            const point n_b = unit_normal(b.poly, k);
            vertices[base] = fringe_vertex{point{g.x + k_h * n_a.x, g.y + k_h * n_a.y}, 0.0};
            vertices[base + 1] = fringe_vertex{point{g.x + k_h * n_b.x, g.y + k_h * n_b.y}, 0.0};
        }
    }
}

// The fan of the interior clusters, from the least (x, y), when there are three or more.
void write_fan(const band &b, std::span<std::uint32_t> indices, std::size_t &at) noexcept {
    if (b.clusters < 3) {
        return;
    }
    std::size_t start = 0;
    for (std::size_t c = 1; c < b.clusters; ++c) {
        const point pc = cluster_point(b, c);
        const point ps = cluster_point(b, start);
        if (pc.x < ps.x || (pc.x == ps.x && pc.y < ps.y)) {
            start = c;
        }
    }
    for (std::size_t j = 1; j + 1 < b.clusters; ++j) {
        write_triangle(indices, at, start, (start + j) % b.clusters, (start + j + 1) % b.clusters);
    }
}

void write_edges(const band &b, std::span<std::uint32_t> indices, std::size_t &at) noexcept {
    const std::size_t n = b.poly.size();
    for (std::size_t e = 0; e < n; ++e) {
        const std::size_t next = (e + 1) % n;
        const std::size_t cs = cluster_of(b, start_interior(b, e));
        const std::size_t ce = cluster_of(b, end_interior(b, e));
        const std::size_t start_ext = exterior_base(b, e) + (corner_is_mitre(b.poly, e) ? 0U : 1U);
        const std::size_t end_ext = exterior_base(b, next);
        if (cs == ce) {
            write_triangle(indices, at, cs, start_ext, end_ext);
        } else {
            write_triangle(indices, at, cs, end_ext, ce);
            write_triangle(indices, at, cs, start_ext, end_ext);
        }
    }
}

void write_chamfers(const band &b, std::span<std::uint32_t> indices, std::size_t &at) noexcept {
    const std::size_t n = b.poly.size();
    for (std::size_t k = 0; k < n; ++k) {
        if (!corner_is_mitre(b.poly, k)) {
            const std::size_t base = exterior_base(b, k);
            write_triangle(indices, at, cluster_of(b, start_interior(b, k)), base, base + 1U);
        }
    }
}

// The band of the outline; false when it has no kept edges to write it from.
[[nodiscard]] bool make_band(const ring &poly, double radius, band &out) noexcept {
    const bool fine = radius < k_h;
    out.poly = poly;
    out.t = fine ? radius - k_fine_margin : k_h;
    out.growth = fine ? k_h - radius : 0.0;
    out.coverage = fine ? radius / k_h : 1.0;
    out.m = inset_core::kept_count(poly, 1.0, out.t);
    if (out.m < 3) {
        return false;
    }
    out.merge = fine;
    out.clusters = 0;
    for (std::size_t i = 0; i < out.m; ++i) {
        out.clusters += !fine || representative(out, i) == i ? 1U : 0U;
    }
    return true;
}

} // namespace

fringe_counts convex_fringe_capacity(std::size_t point_count) noexcept {
    return fringe_counts{3 * point_count, 3 * (4 * point_count - 2)};
}

fringe_counts write_convex_fringe(std::span<const point> outline, std::span<fringe_vertex> vertices,
                                  std::span<std::uint32_t> indices) noexcept {
    const fringe_counts cap = convex_fringe_capacity(outline.size());
    const double area2 = twice_area_of(outline);
    if (outline.size() < 3 || !(area2 != 0.0) || vertices.size() < cap.vertices ||
        indices.size() < cap.indices) {
        return fringe_counts{0, 0};
    }
    band b{};
    if (!make_band(make_ring(outline, area2 < 0.0), convex_inscribed_radius(outline), b)) {
        return fringe_counts{0, 0};
    }
    std::size_t at = 0;
    write_interior(b, vertices);
    write_exterior(b, vertices);
    write_fan(b, indices, at);
    write_edges(b, indices, at);
    write_chamfers(b, indices, at);
    const std::size_t exterior = exterior_base(b, b.poly.size()) - b.clusters;
    return fringe_counts{b.clusters + exterior, at};
}

} // namespace glintfx::draw2d
