// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/convex_fringe.hpp"

#include <array>
#include <cmath>
#include <cstdint>

#include "draw2d/convex_inset_core.hpp"

// draw2d/convex_fringe.cpp - R2D-EDGE-SMOOTHING, fatia E1: the band of a closed convex outline
// (convex_fringe.hpp, auditoria §2.1 to §2.3). Cost O(n^2) on every path (parecer-cto.md, F3): the
// per-edge data and the kept edges are computed once; every later pass is O(n), or O(m^2) for the
// clusters of a thin shape.
//   - The outline is read counter-clockwise without repeated points (the ring): the input itself
//     when it has no repeats, else a copy of its distinct points at the start of the output.
//   - The interior is the inset of the outline at h; for a thin shape (r < h) it is the inset at
//     r, and its coincident vertices are merged into clusters, with coverage r / h.
//   - The exterior is the outline pushed out by h (a thin shape is grown first by h - r): a mitre
//     per corner when the turn is at most 90 degrees, else a chamfer, two vertices and a triangle.
//   - Each edge is a quadrilateral (interior start, interior end, exterior end, exterior start);
//     when the two interior ends are one cluster the quadrilateral is one triangle.
//
// STORAGE, all inside the caller's spans (nothing is allocated). The output vertices hold, in
// order: [ring copy, when the outline had repeats] [raw interior, one per kept edge] [raw exterior,
// in corner order]. The raw interior keeps each cluster's id in its coverage field until the end;
// the clusters are then compacted to the first slots, and the exterior is moved right after them.
namespace glintfx::draw2d {
namespace {

using point = pixel_position_wide;
using inset_core::edge_cache;
using inset_core::kept_bits;

constexpr double k_h = 0.5;
constexpr double k_same = 1e-9;
// Bisections of the radius of a thin shape, on [0, h]: 48 halvings reach 2e-15 px.
constexpr std::size_t k_fine_steps = 48;

// The outline, counter-clockwise and without repeated points.
// Every vertex is read relative to `origin` (the first outline point). The inset's line constants
// are n . p, and far from the origin they lose the digits that the corners need; relative to a
// nearby origin they keep them. The output is moved back to the outline's frame at the end.
struct ring {
    std::span<const point> input;
    std::span<fringe_vertex> copy;
    point origin{};
    bool reversed = false;
    bool copied = false;
    std::size_t count = 0;

    [[nodiscard]] std::size_t size() const noexcept { return count; }
    [[nodiscard]] point vertex(std::size_t k) const noexcept {
        if (copied) {
            return copy[k].position;
        }
        const point raw = input[reversed ? input.size() - 1 - k : k];
        return point{raw.x - origin.x, raw.y - origin.y};
    }
};

[[nodiscard]] bool same_exact(const point &a, const point &b) noexcept {
    return a.x == b.x && a.y == b.y;
}

// The corner b between the edges a to b and b to c is reflex when their cross product is negative,
// in the ring's frame. O(1).
[[nodiscard]] bool reflex_corner(const point &a, const point &b, const point &c) noexcept {
    return (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x) < 0.0;
}

// Drops the corners that are reflex in the doubles it is given, and compacts the ring to the front
// of `ring_points`; returns its new size. An outline convex in exact arithmetic can have one such
// corner after rounding at 1e5 px: two near neighbours are then turned a few ulps the wrong way.
// For an outline convex in exact arithmetic the dropped corner lies within the rounding of its
// coordinates, about one ulp, from the chord of its neighbours (measured in the test sweeps up to
// 1e6 px). Each pass is
// O(m). A pass that drops nothing ends the loop, and every pass that drops a corner lowers the
// count, so the loop ends. The ring never goes below three corners.
[[nodiscard]] std::size_t drop_reflex(std::span<fringe_vertex> ring_points) noexcept {
    const std::size_t m = ring_points.size();
    std::array<bool, inset_core::k_max_outline> live{};
    std::array<std::uint32_t, inset_core::k_max_outline> order{};
    for (std::size_t i = 0; i < m; ++i) {
        live[i] = true;
    }
    std::size_t count = m;
    bool dropped = true;
    while (dropped && count > 3) {
        dropped = false;
        std::size_t q = 0;
        for (std::size_t i = 0; i < m; ++i) {
            if (live[i]) {
                order[q++] = static_cast<std::uint32_t>(i);
            }
        }
        for (std::size_t j = 0; j < q && count > 3; ++j) {
            const std::size_t prev = order[(j + q - 1) % q];
            const std::size_t cur = order[j];
            const std::size_t next = order[(j + 1) % q];
            if (reflex_corner(ring_points[prev].position, ring_points[cur].position,
                              ring_points[next].position)) {
                live[cur] = false;
                --count;
                dropped = true;
            }
        }
    }
    std::size_t c = 0;
    for (std::size_t i = 0; i < m; ++i) {
        if (live[i]) {
            ring_points[c++] = ring_points[i];
        }
    }
    return c;
}

// O(n). The ring is read in the outline's frame relative to its first point. When the outline has
// repeats or a reflex corner, copies the distinct points, relative and counter-clockwise, into
// `storage` (which has room for all of them) and drops the reflex corners there; otherwise it reads
// the outline in place.
[[nodiscard]] ring make_ring(std::span<const point> outline, std::span<fringe_vertex> storage,
                             bool reversed) noexcept {
    const std::size_t n = outline.size();
    const auto read = [&](std::size_t t) { return outline[reversed ? n - 1 - t : t]; };
    const point origin = outline[0];
    const auto rel = [&](std::size_t t) {
        const point p = read(t);
        return point{p.x - origin.x, p.y - origin.y};
    };
    ring r{.input = outline, .copy = storage, .origin = origin, .reversed = reversed};
    bool reflex = false;
    for (std::size_t t = 0; t < n; ++t) {
        r.count += same_exact(read(t), read((t + n - 1) % n)) ? 0U : 1U;
        reflex = reflex || reflex_corner(rel((t + n - 1) % n), rel(t), rel((t + 1) % n));
    }
    if (r.count == n && !reflex) {
        return r;
    }
    r.copied = true;
    std::size_t c = 0;
    for (std::size_t t = 0; t < n; ++t) {
        if (!same_exact(read(t), read((t + n - 1) % n))) {
            storage[c++] = fringe_vertex{rel(t), 0.0};
        }
    }
    r.count = drop_reflex(storage.first(c));
    return r;
}

// Everything the writers share. The cache and the bits belong to the ring.
struct band {
    ring poly{};
    edge_cache *cache = nullptr; // owned by write_convex_fringe: uninitialised, filled by prepare
    kept_bits kept{};
    double t = k_h;           // distance of the interior
    double growth = 0.0;      // how far the outline grows (thin shapes only)
    double coverage = 1.0;    // coverage of the interior
    bool merge = false;       // thin shapes: coincident interior vertices share a cluster
    std::size_t base = 0;     // first slot of the raw interior: after the ring copy, if any
    std::size_t m = 0;        // interior vertices, one per kept edge
    std::size_t clusters = 0; // interior vertices after merging
};

[[nodiscard]] point normal_of(const band &b, std::size_t k) noexcept {
    return point{b.cache->nx[k], b.cache->ny[k]};
}

[[nodiscard]] std::size_t previous(std::size_t k, std::size_t n) noexcept {
    return (k + n - 1) % n;
}

// The mitre direction (n_a + n_b) / (1 + n_a . n_b) at corner k; the offset is h times it. O(1).
[[nodiscard]] point mitre_direction(const band &b, std::size_t k) noexcept {
    const std::size_t n = b.poly.size();
    const point n_a = normal_of(b, previous(k, n));
    const point n_b = normal_of(b, k);
    const double scale = 1.0 / (1.0 + n_a.x * n_b.x + n_a.y * n_b.y);
    return point{scale * (n_a.x + n_b.x), scale * (n_a.y + n_b.y)};
}

[[nodiscard]] bool corner_is_mitre(const band &b, std::size_t k) noexcept {
    const std::size_t n = b.poly.size();
    const point n_a = normal_of(b, previous(k, n));
    const point n_b = normal_of(b, k);
    return n_a.x * n_b.x + n_a.y * n_b.y >= 0.0;
}

// The corner k of the outline, grown by `growth` along its mitre direction. O(1).
[[nodiscard]] point grown_corner(const band &b, std::size_t k) noexcept {
    const point v = b.poly.vertex(k);
    const point d = mitre_direction(b, k);
    return point{v.x + b.growth * d.x, v.y + b.growth * d.y};
}

[[nodiscard]] bool same_point(const point &a, const point &b) noexcept {
    return std::abs(a.x - b.x) <= k_same && std::abs(a.y - b.y) <= k_same;
}

[[nodiscard]] std::size_t cluster_id(std::span<const fringe_vertex> v, const band &b,
                                     std::size_t j) noexcept {
    return static_cast<std::size_t>(v[b.base + j].coverage);
}

// The mean of the raw interior vertices of cluster c. Its members are at j >= c (a cluster id never
// exceeds the index of its member), so the scan starts at c: the slots below c may already hold
// compacted clusters, and nothing needed is among them. O(m), or O(1) for a shape that is not thin.
[[nodiscard]] point cluster_point(const band &b, std::span<const fringe_vertex> v,
                                  std::size_t c) noexcept {
    if (!b.merge) {
        return v[b.base + c].position;
    }
    point sum{};
    std::size_t count = 0;
    for (std::size_t j = c; j < b.m; ++j) {
        if (cluster_id(v, b, j) == c) {
            const point p = v[b.base + j].position;
            sum.x += p.x;
            sum.y += p.y;
            ++count;
        }
    }
    return count == 0
               ? sum
               : point{sum.x / static_cast<double>(count), sum.y / static_cast<double>(count)};
}

// The three cluster ids of one triangle, in counter-clockwise order.
struct triangle_index {
    std::size_t a;
    std::size_t b;
    std::size_t c;
};

void write_triangle(std::span<std::uint32_t> indices, std::size_t &at,
                    const triangle_index &t) noexcept {
    indices[at] = static_cast<std::uint32_t>(t.a);
    indices[at + 1] = static_cast<std::uint32_t>(t.b);
    indices[at + 2] = static_cast<std::uint32_t>(t.c);
    at += 3;
}

// Chooses the interior and fills the per-edge data and the kept bits. A shape whose inset at h
// keeps three edges is not thin: its band is at h, with the kept edges of the inset at h. Only a
// thin shape (r < h) is searched, on [0, h]; its interior is the inset at the exact radius found by
// the bisection, and the kept edges are the lines left in the deque by the sweep at that radius, so
// the bisection and the band use one criterion. False when the interior has fewer than three edges.
[[nodiscard]] bool prepare(band &b) noexcept {
    if (!inset_core::fill(b.poly, 1.0, *b.cache)) {
        return false;
    }
    // The decision and the bisection each cost O(n) per step (has_area); the one O(n^2) pass that
    // marks the kept edges of a non-thin shape is the last one (parecer-cto.md, adendo L5).
    inset_core::deque_storage dq{};
    const bool fine = !inset_core::has_area(b.poly, *b.cache, k_h, dq).area;
    b.base = b.poly.copied ? b.poly.size() : 0;
    b.merge = fine;
    if (!fine) {
        b.t = k_h;
        b.growth = 0.0;
        b.coverage = 1.0;
        b.m = inset_core::mark_kept(b.poly, *b.cache, b.t, b.kept);
        return b.m >= 3;
    }
    const double radius = inset_core::bisect_radius(b.poly, *b.cache, k_h, k_fine_steps);
    const inset_core::sweep_result at_radius = inset_core::has_area(b.poly, *b.cache, radius, dq);
    b.t = radius;
    b.growth = k_h - radius;
    b.coverage = radius / k_h;
    b.m = at_radius.area ? inset_core::mark_deque(dq, at_radius, b.poly.size(), b.kept) : 0;
    return b.m >= 3;
}

// One raw interior vertex, the corner of the kept lines a and c. Its coverage is 1 when that corner
// exists and 0 when the lines are parallel; assign_clusters overwrites the field afterwards.
void write_corner(const inset_core::recessed_outline<ring> &at_distance, fringe_vertex &out,
                  std::size_t a, std::size_t c) noexcept {
    const bool exists = inset_core::corner_exists(at_distance.edges, a, c);
    out = fringe_vertex{inset_core::recessed(at_distance, a, c), exists ? 1.0 : 0.0};
}

// A parallel pair of kept lines has no corner. It happens only where the region is a point or a
// segment (the radius of a thin shape), and that corner takes the nearest existing one before it,
// or the first existing one when none comes before. O(m).
void repair_parallel_corners(std::span<fringe_vertex> interior) noexcept {
    std::size_t first_valid = interior.size();
    for (std::size_t k = 0; k < interior.size() && first_valid == interior.size(); ++k) {
        if (interior[k].coverage == 1.0) {
            first_valid = k;
        }
    }
    if (first_valid == interior.size()) {
        return;
    }
    std::size_t last = first_valid;
    for (std::size_t k = 0; k < interior.size(); ++k) {
        if (interior[k].coverage == 1.0) {
            last = k;
        } else {
            interior[k].position = interior[last].position;
        }
    }
}

// The raw interior: slot base + j holds the corner between kept edge j and kept edge j + 1. O(n).
void write_raw_interior(const band &b, std::span<fringe_vertex> v) noexcept {
    const std::size_t n = b.poly.size();
    const inset_core::recessed_outline at_distance{b.poly, *b.cache, b.t};
    std::size_t kept = 0;
    std::size_t first = n;
    std::size_t prev = n;
    for (std::size_t i = 0; i < n; ++i) {
        if (!b.kept.test(i)) {
            continue;
        }
        if (prev == n) {
            first = i;
        } else {
            write_corner(at_distance, v[b.base + kept - 1], prev, i);
        }
        prev = i;
        ++kept;
    }
    write_corner(at_distance, v[b.base + kept - 1], prev, first);
    if (b.merge) {
        repair_parallel_corners(v.subspan(b.base, kept));
    }
}

// The first interior vertex before j that coincides with j, in a thin shape. O(j).
[[nodiscard]] bool coincident_earlier(const band &b, std::span<const fringe_vertex> v,
                                      std::size_t j, std::size_t &earlier) noexcept {
    for (std::size_t i = 0; i < j; ++i) {
        if (same_point(v[b.base + i].position, v[b.base + j].position)) {
            earlier = i;
            return true;
        }
    }
    return false;
}

// Gives every raw interior vertex its cluster id, kept in its coverage field. A thin shape's vertex
// that coincides with an earlier one takes that one's cluster; any other opens a new cluster.
// Returns the number of clusters. O(m^2) for a thin shape, O(m) otherwise.
[[nodiscard]] std::size_t assign_clusters(const band &b, std::span<fringe_vertex> v) noexcept {
    std::size_t clusters = 0;
    for (std::size_t j = 0; j < b.m; ++j) {
        std::size_t earlier = 0;
        std::size_t id = clusters;
        if (b.merge && coincident_earlier(b, v, j, earlier)) {
            id = cluster_id(v, b, earlier);
        } else {
            ++clusters;
        }
        v[b.base + j].coverage = static_cast<double>(id);
    }
    return clusters;
}

// Number of exterior vertices: one per mitre corner, two per chamfer. O(n).
[[nodiscard]] std::size_t exterior_count(const band &b) noexcept {
    std::size_t count = 0;
    for (std::size_t k = 0; k < b.poly.size(); ++k) {
        count += corner_is_mitre(b, k) ? 1U : 2U;
    }
    return count;
}

// The raw exterior, right after the raw interior, in corner order. O(n).
void write_exterior_raw(const band &b, std::span<fringe_vertex> v) noexcept {
    const std::size_t n = b.poly.size();
    std::size_t at = b.base + b.m;
    for (std::size_t k = 0; k < n; ++k) {
        const point g = grown_corner(b, k);
        if (corner_is_mitre(b, k)) {
            const point d = mitre_direction(b, k);
            v[at++] = fringe_vertex{point{g.x + k_h * d.x, g.y + k_h * d.y}, 0.0};
        } else {
            const point n_a = normal_of(b, previous(k, n));
            const point n_b = normal_of(b, k);
            v[at++] = fringe_vertex{point{g.x + k_h * n_a.x, g.y + k_h * n_a.y}, 0.0};
            v[at++] = fringe_vertex{point{g.x + k_h * n_b.x, g.y + k_h * n_b.y}, 0.0};
        }
    }
}

// The fan of the clusters, from the least (x, y), when there are three or more. O(C * m).
void write_fan(const band &b, std::span<const fringe_vertex> v, std::span<std::uint32_t> indices,
               std::size_t &at) noexcept {
    if (b.clusters < 3) {
        return;
    }
    std::size_t start = 0;
    point least = cluster_point(b, v, 0);
    for (std::size_t c = 1; c < b.clusters; ++c) {
        const point pc = cluster_point(b, v, c);
        if (pc.x < least.x || (pc.x == least.x && pc.y < least.y)) {
            start = c;
            least = pc;
        }
    }
    for (std::size_t j = 1; j + 1 < b.clusters; ++j) {
        write_triangle(indices, at,
                       {start, (start + j) % b.clusters, (start + j + 1) % b.clusters});
    }
}

// One quadrilateral per edge, from the clusters of its interior ends and its exterior ends. The
// running counts give the kept edges before each edge and the exterior offset of each corner: O(n).
void write_edges(const band &b, std::span<const fringe_vertex> v, std::span<std::uint32_t> indices,
                 std::size_t &at) noexcept {
    const std::size_t n = b.poly.size();
    const std::size_t m = b.m;
    const std::size_t clusters = b.clusters;
    std::size_t kept_before = 0;
    std::size_t offset = 0; // exterior vertices of the corners before this edge's corner
    for (std::size_t e = 0; e < n; ++e) {
        const bool keep = b.kept.test(e);
        const std::size_t start_int = (kept_before + m - 1) % m;
        const std::size_t end_int = keep ? kept_before : start_int;
        const std::size_t cs = cluster_id(v, b, start_int);
        const std::size_t ce = cluster_id(v, b, end_int);
        const bool mitre = corner_is_mitre(b, e);
        const std::size_t start_ext = clusters + offset + (mitre ? 0U : 1U);
        const std::size_t next_offset = offset + (mitre ? 1U : 2U);
        const std::size_t end_ext = e + 1 < n ? clusters + next_offset : clusters;
        if (cs == ce) {
            write_triangle(indices, at, {cs, start_ext, end_ext});
        } else {
            write_triangle(indices, at, {cs, end_ext, ce});
            write_triangle(indices, at, {cs, start_ext, end_ext});
        }
        offset = next_offset;
        kept_before += keep ? 1U : 0U;
    }
}

// One triangle per chamfer, from the cluster of its interior vertex. O(n).
void write_chamfers(const band &b, std::span<const fringe_vertex> v,
                    std::span<std::uint32_t> indices, std::size_t &at) noexcept {
    const std::size_t n = b.poly.size();
    const std::size_t m = b.m;
    std::size_t kept_before = 0;
    std::size_t offset = 0;
    for (std::size_t k = 0; k < n; ++k) {
        const bool keep = b.kept.test(k);
        const bool mitre = corner_is_mitre(b, k);
        if (!mitre) {
            const std::size_t start_int = (kept_before + m - 1) % m;
            const std::size_t base = b.clusters + offset;
            write_triangle(indices, at, {cluster_id(v, b, start_int), base, base + 1U});
        }
        offset += mitre ? 1U : 2U;
        kept_before += keep ? 1U : 0U;
    }
}

// Moves the clusters to the first slots and the exterior right after them. Cluster c is written
// at slot c after its mean is read; its members are at slots >= c, which are not yet written.
// The exterior moves down, forward, and its source is always above its destination. O(C * m).
void compact(const band &b, std::span<fringe_vertex> v, std::size_t exterior) noexcept {
    const std::size_t clusters = b.clusters;
    for (std::size_t c = 0; c < clusters; ++c) {
        const point p = cluster_point(b, v, c);
        v[c] = fringe_vertex{p, b.coverage};
    }
    const std::size_t from = b.base + b.m;
    if (from != clusters) {
        for (std::size_t t = 0; t < exterior; ++t) {
            v[clusters + t] = v[from + t];
        }
    }
}

// Moves the first `count` written vertices from the ring's frame back to the outline's. O(count).
void restore_origin(point origin, std::span<fringe_vertex> v, std::size_t count) noexcept {
    for (std::size_t i = 0; i < count; ++i) {
        v[i].position.x += origin.x;
        v[i].position.y += origin.y;
    }
}

// Twice the signed area, measured from the first vertex, as in convex_inset.cpp: the origin-based
// shoelace sum cancels to zero far from the origin. O(n).
[[nodiscard]] double twice_area_of(std::span<const point> outline) noexcept {
    double sum = 0.0;
    const std::size_t n = outline.size();
    const point o = outline[0];
    for (std::size_t i = 0; i < n; ++i) {
        const point a = outline[i];
        const point b = outline[(i + 1) % n];
        const double ax = a.x - o.x;
        const double ay = a.y - o.y;
        const double bx = b.x - o.x;
        const double by = b.y - o.y;
        sum += ax * by - bx * ay;
    }
    return sum;
}

} // namespace

fringe_counts convex_fringe_capacity(std::size_t point_count) noexcept {
    return fringe_counts{3 * point_count, 3 * (4 * point_count - 2)};
}

fringe_counts write_convex_fringe(std::span<const point> outline, std::span<fringe_vertex> vertices,
                                  std::span<std::uint32_t> indices) noexcept {
    const fringe_counts cap = convex_fringe_capacity(outline.size());
    if (outline.size() < 3 || outline.size() > inset_core::k_max_outline ||
        vertices.size() < cap.vertices || indices.size() < cap.indices) {
        return fringe_counts{0, 0};
    }
    const double area2 = twice_area_of(outline);
    if (!(area2 != 0.0)) {
        return fringe_counts{0, 0};
    }
    edge_cache cache;
    band b;
    b.cache = &cache;
    b.poly = make_ring(outline, vertices, area2 < 0.0);
    if (b.poly.size() < 3 || !prepare(b)) {
        return fringe_counts{0, 0};
    }
    write_raw_interior(b, vertices);
    b.clusters = assign_clusters(b, vertices);
    const std::size_t exterior = exterior_count(b);
    if (b.base + b.m + exterior > vertices.size()) {
        return fringe_counts{0, 0};
    }
    write_exterior_raw(b, vertices);
    std::size_t at = 0;
    write_fan(b, vertices, indices, at);
    write_edges(b, vertices, indices, at);
    write_chamfers(b, vertices, indices, at);
    compact(b, vertices, exterior);
    const std::size_t written = b.clusters + exterior;
    restore_origin(b.poly.origin, vertices, written);
    return fringe_counts{written, at};
}

} // namespace glintfx::draw2d
