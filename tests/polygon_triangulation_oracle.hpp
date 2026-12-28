// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once
// polygon_triangulation_oracle - R2D-FILL-POLYGON, P7 (Emenda 19, Emenda 20): the oracle and the
// scene helpers shared by the two P7 test executables. The oracle reads the input contours only:
// the winding of a point is counted on them, and the triangles of the call are judged against it.
// Every helper is inline, so the two executables may include this header without a link clash.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <print>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/exact_cross.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_triangulation.hpp"
#include "draw2d/polygon_winding.hpp"
#include "harness/check.hpp"

namespace glintfx::test_p7 {

using glintfx::gltfx_fill_rule;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::exact_cross;
using glintfx::draw2d::filled_by_rule;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::release_triangle_points;
using glintfx::draw2d::triangulate_polygon;
using glintfx::draw2d::triangulation_input;
using glintfx::draw2d::triangulation_report;
using glintfx::draw2d::triangulation_status;

// The pairwise checks (T-junctions and overlap) are brute force: they run up to this many
// triangles, and a larger call is counted as skipped by the pairwise check.
inline constexpr std::size_t k_pairwise_limit = 2048;

inline int checks = 0;

inline void check(bool ok, std::string_view name) {
    ++checks;
    if (!ok) {
        std::println("polygon_triangulation_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// A scene: the points of every contour, and the exclusive end of each contour.
struct scene {
    std::vector<gltfx_vec2_world> points;
    std::vector<std::uint32_t> ends;
};

inline void add_contour(scene &s, std::initializer_list<gltfx_vec2_world> pts) {
    for (gltfx_vec2_world p : pts) {
        s.points.push_back(p);
    }
    s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
}

inline scene scene_of(std::initializer_list<std::initializer_list<gltfx_vec2_world>> contours) {
    scene s;
    for (const auto &c : contours) {
        for (gltfx_vec2_world p : c) {
            s.points.push_back(p);
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

// The input edges read from the contours, each one closing to its first point.
inline std::vector<polygon_edge> edges_of(const scene &s) {
    std::vector<polygon_edge> list;
    std::size_t first = 0;
    for (std::uint32_t end : s.ends) {
        for (std::size_t i = first; i < end; ++i) {
            const std::size_t next = i + 1 < end ? i + 1 : first;
            list.push_back(polygon_edge{s.points[i], s.points[next]});
        }
        first = end;
    }
    return list;
}

// Sunday's count of one edge around p, exact on the signs.
inline int edge_sunday(const polygon_edge &e, gltfx_vec2_world p) {
    if (e.from.y <= p.y) {
        if (e.to.y > p.y && exact_cross(e.from, e.to, e.from, p).sign > 0) {
            return 1;
        }
        return 0;
    }
    if (e.to.y <= p.y && exact_cross(e.from, e.to, e.from, p).sign < 0) {
        return -1;
    }
    return 0;
}

inline std::int64_t winding_of(const std::vector<polygon_edge> &edges, gltfx_vec2_world p) {
    std::int64_t total = 0;
    for (const polygon_edge &e : edges) {
        total += edge_sunday(e, p);
    }
    return total;
}

// The output of one call, copied out of its buffer.
struct run_out {
    triangulation_status status = triangulation_status::fault;
    triangulation_report rep{};
    std::vector<gltfx_vec2_world> tris; // three positions per triangle, counterclockwise
};

inline std::vector<gltfx_vec2_world> copy_of(const pod_buffer<gltfx_vec2_world> &buffer) {
    if (buffer.data == nullptr) {
        return {};
    }
    return std::vector<gltfx_vec2_world>(buffer.data, buffer.data + buffer.size);
}

inline run_out run(const scene &s, gltfx_fill_rule rule) {
    pod_buffer<gltfx_vec2_world> out;
    run_out r;
    const triangulation_input in{std::span<const gltfx_vec2_world>{s.points},
                                 std::span<const std::uint32_t>{s.ends}, rule};
    r.status = triangulate_polygon(default_batch_allocator(), in, out, r.rep);
    r.tris = copy_of(out);
    release_triangle_points(default_batch_allocator(), out);
    return r;
}

// Sign of the turn a, b, p: the exact cross product (b - a) x (p - a).
inline int turn(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world p) {
    return exact_cross(a, b, a, p).sign;
}

// The bounding box of a triangle, and whether a point lies in it (closed box).
struct box {
    double x0;
    double y0;
    double x1;
    double y1;
};

inline std::vector<box> boxes_of(const std::vector<gltfx_vec2_world> &tris) {
    std::vector<box> out;
    out.reserve(tris.size() / 3);
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        box b{tris[t].x, tris[t].y, tris[t].x, tris[t].y};
        for (std::size_t v = 1; v < 3; ++v) {
            b.x0 = std::min(b.x0, tris[t + v].x);
            b.y0 = std::min(b.y0, tris[t + v].y);
            b.x1 = std::max(b.x1, tris[t + v].x);
            b.y1 = std::max(b.y1, tris[t + v].y);
        }
        out.push_back(b);
    }
    return out;
}

inline bool in_box(const box &b, gltfx_vec2_world p) {
    return p.x >= b.x0 && p.x <= b.x1 && p.y >= b.y0 && p.y <= b.y1;
}

// T1: every triangle is strictly counterclockwise.
inline bool check_orientation(const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    bool ok = tris.size() % 3 == 0;
    for (std::size_t t = 0; ok && t < tris.size(); t += 3) {
        ok = turn(tris[t], tris[t + 1], tris[t + 2]) > 0;
    }
    check(ok, name);
    return ok;
}

// T3: no vertex of a triangle lies in the open interior of an edge of another triangle. Brute force
// with the box of each triangle as the first filter, so it is exact and quadratic only in the worst
// case.
inline void check_t_junctions(const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    const std::size_t count = tris.size() / 3;
    const std::vector<box> boxes = boxes_of(tris);
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t v = 0; v < 3; ++v) {
            const gltfx_vec2_world p = tris[3 * i + v];
            for (std::size_t j = 0; j < count; ++j) {
                if (j == i || !in_box(boxes[j], p)) {
                    continue;
                }
                for (std::size_t e = 0; e < 3; ++e) {
                    const gltfx_vec2_world a = tris[3 * j + e];
                    const gltfx_vec2_world b = tris[3 * j + (e + 1) % 3];
                    if (turn(a, b, p) != 0) {
                        continue;
                    }
                    const double dot_a = (p.x - a.x) * (b.x - a.x) + (p.y - a.y) * (b.y - a.y);
                    const double dot_b = (p.x - b.x) * (a.x - b.x) + (p.y - b.y) * (a.y - b.y);
                    check(!(dot_a > 0 && dot_b > 0), name);
                }
            }
        }
    }
}

// True when some edge of triangle a has every vertex of triangle b on its closed right side.
inline bool separated_by_edge_of(const std::vector<gltfx_vec2_world> &tris, std::size_t a,
                                 std::size_t b) {
    for (std::size_t e = 0; e < 3; ++e) {
        const gltfx_vec2_world p = tris[3 * a + e];
        const gltfx_vec2_world q = tris[3 * a + (e + 1) % 3];
        bool all_outside = true;
        for (std::size_t v = 0; v < 3 && all_outside; ++v) {
            all_outside = turn(p, q, tris[3 * b + v]) <= 0;
        }
        if (all_outside) {
            return true;
        }
    }
    return false;
}

// T6: no two triangles overlap in their interiors (separating axis, exact signs, touching allowed).
// A pair whose boxes do not overlap is separated at once.
inline void check_overlap(const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    const std::size_t count = tris.size() / 3;
    const std::vector<box> boxes = boxes_of(tris);
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t j = i + 1; j < count; ++j) {
            const box &a = boxes[i];
            const box &b = boxes[j];
            if (a.x1 <= b.x0 || b.x1 <= a.x0 || a.y1 <= b.y0 || b.y1 <= a.y0) {
                continue;
            }
            check(separated_by_edge_of(tris, i, j) || separated_by_edge_of(tris, j, i), name);
        }
    }
}

inline double dist_to_segment(gltfx_vec2_world p, gltfx_vec2_world a, gltfx_vec2_world b) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double len2 = dx * dx + dy * dy;
    double t = 0;
    if (len2 > 0) {
        t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0, 1.0);
    }
    const double qx = a.x + t * dx - p.x;
    const double qy = a.y + t * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

struct cover_counts {
    std::size_t samples = 0;
    std::size_t skipped = 0;
};

// A sample is clean when no input edge is within 1e-6 of it and no triangle edge passes through it.
inline bool sample_is_clean(gltfx_vec2_world p, const std::vector<polygon_edge> &edges,
                            const std::vector<gltfx_vec2_world> &tris,
                            const std::vector<box> &boxes) {
    for (const polygon_edge &e : edges) {
        if (dist_to_segment(p, e.from, e.to) < 1e-6) {
            return false;
        }
    }
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        if (!in_box(boxes[t / 3], p)) {
            continue;
        }
        for (std::size_t e = 0; e < 3; ++e) {
            const gltfx_vec2_world a = tris[t + e];
            const gltfx_vec2_world b = tris[t + (e + 1) % 3];
            if (turn(a, b, p) == 0 || dist_to_segment(p, a, b) < 1e-9) {
                return false;
            }
        }
    }
    return true;
}

inline int containing_triangles(gltfx_vec2_world p, const std::vector<gltfx_vec2_world> &tris,
                                const std::vector<box> &boxes) {
    int inside = 0;
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        if (in_box(boxes[t / 3], p) && turn(tris[t], tris[t + 1], p) > 0 &&
            turn(tris[t + 1], tris[t + 2], p) > 0 && turn(tris[t + 2], tris[t], p) > 0) {
            ++inside;
        }
    }
    return inside;
}

// T5: cover. A clean sample inside the filled set lies in exactly one triangle, and one outside it
// in none. Samples near an edge are skipped and counted; more than 10% skips fails the check.
inline cover_counts check_cover(const scene &s, gltfx_fill_rule rule,
                                const std::vector<gltfx_vec2_world> &tris, std::uint64_t seed,
                                std::size_t samples, std::string_view name) {
    const std::vector<polygon_edge> edges = edges_of(s);
    const std::vector<box> boxes = boxes_of(tris);
    double x0 = s.points[0].x;
    double x1 = x0;
    double y0 = s.points[0].y;
    double y1 = y0;
    for (gltfx_vec2_world p : s.points) {
        x0 = std::min(x0, p.x);
        x1 = std::max(x1, p.x);
        y0 = std::min(y0, p.y);
        y1 = std::max(y1, p.y);
    }
    cover_counts c;
    std::uint64_t state = seed;
    const auto unit = [&state]() {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<double>(state >> 11) / 9007199254740992.0;
    };
    for (std::size_t i = 0; i < samples; ++i) {
        const gltfx_vec2_world p{x0 + unit() * (x1 - x0), y0 + unit() * (y1 - y0)};
        if (!sample_is_clean(p, edges, tris, boxes)) {
            ++c.skipped;
            continue;
        }
        ++c.samples;
        const bool painted = filled_by_rule(winding_of(edges, p), rule);
        check(containing_triangles(p, tris, boxes) == (painted ? 1 : 0), name);
    }
    check(c.skipped * 10 <= samples, name);
    return c;
}

// T4: conformity. A directed edge of a triangle with no twin in another triangle lies on the
// boundary of the painted set: the painted side is on its left and the other side is not painted.
// The twins are found by a map of the directed edges, so the check is O(T log T).
inline void check_conformity(const scene &s, gltfx_fill_rule rule,
                             const std::vector<gltfx_vec2_world> &tris, std::string_view name) {
    using key = std::pair<double, double>;
    const auto key_of = [](gltfx_vec2_world p) { return key{p.x, p.y}; };
    const std::vector<polygon_edge> edges = edges_of(s);
    std::map<std::pair<key, key>, std::size_t> directed;
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        for (std::size_t e = 0; e < 3; ++e) {
            ++directed[{key_of(tris[t + e]), key_of(tris[t + (e + 1) % 3])}];
        }
    }
    for (std::size_t t = 0; t < tris.size(); t += 3) {
        for (std::size_t e = 0; e < 3; ++e) {
            const gltfx_vec2_world a = tris[t + e];
            const gltfx_vec2_world b = tris[t + (e + 1) % 3];
            if (directed.contains({key_of(b), key_of(a)})) {
                continue;
            }
            const double mx = (a.x + b.x) / 2;
            const double my = (a.y + b.y) / 2;
            const double len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
            const double nx = -(b.y - a.y) / len * 1e-4;
            const double ny = (b.x - a.x) / len * 1e-4;
            const bool left = filled_by_rule(winding_of(edges, {mx + nx, my + ny}), rule);
            const bool right = filled_by_rule(winding_of(edges, {mx - nx, my - ny}), rule);
            check(left && !right, name);
        }
    }
}

// The whole oracle of one scene under one rule. Returns whether the pairwise checks ran (the call
// has at most k_pairwise_limit triangles).
inline bool oracle(const scene &s, gltfx_fill_rule rule, const run_out &r, std::uint64_t seed,
                   std::size_t samples, std::string_view name) {
    check(r.status == triangulation_status::ok, name);
    check(check_orientation(r.tris, name), name);
    const bool pairwise = r.tris.size() / 3 <= k_pairwise_limit;
    if (pairwise) {
        check_t_junctions(r.tris, name);
        check_overlap(r.tris, name);
    }
    check_cover(s, rule, r.tris, seed, samples, name);
    check_conformity(s, rule, r.tris, name);
    return pairwise;
}

// FNV-1a over the triangles: the count, then the bit pattern of every position, in order. Only
// integers feed it, so the digest does not depend on the standard library of the platform.
inline std::uint64_t fnv_of(const run_out &r) {
    std::uint64_t h = 14695981039346656037ULL;
    const auto mix = [&h](std::uint64_t v) {
        for (int i = 0; i < 8; ++i) {
            h ^= (v >> (8U * static_cast<unsigned>(i))) & 0xffULL;
            h *= 1099511628211ULL;
        }
    };
    mix(r.rep.triangles);
    for (gltfx_vec2_world p : r.tris) {
        mix(std::bit_cast<std::uint64_t>(p.x));
        mix(std::bit_cast<std::uint64_t>(p.y));
    }
    return h;
}

inline std::uint64_t ceil_log2_of(std::uint64_t v) {
    std::uint64_t bits = 0;
    while ((std::uint64_t{1} << bits) < v) {
        ++bits;
    }
    return bits;
}

// The generator of the random families: a fixed seed, one step of a 64-bit LCG per draw.
inline std::uint64_t next_draw(std::uint64_t &state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state >> 33;
}

// Star-shaped contours: one to three simple contours of three to 64 points around a random centre.
inline scene star_scene(std::uint64_t &state) {
    scene s;
    const std::uint64_t contours = 1 + next_draw(state) % 3;
    for (std::uint64_t c = 0; c < contours; ++c) {
        const std::uint64_t n = 3 + next_draw(state) % 62;
        const auto cx =
            static_cast<double>(static_cast<std::int64_t>(next_draw(state) % 801) - 400);
        const auto cy =
            static_cast<double>(static_cast<std::int64_t>(next_draw(state) % 801) - 400);
        for (std::uint64_t i = 0; i < n; ++i) {
            const double jitter = 0.25 * static_cast<double>(next_draw(state) % 4);
            const double angle = 2.0 * 3.14159265358979323846 * (static_cast<double>(i) + jitter) /
                                 static_cast<double>(n);
            const double radius = 32.0 + static_cast<double>(next_draw(state) % 481);
            s.points.push_back(gltfx_vec2_world{std::round(cx + radius * std::cos(angle)),
                                                std::round(cy + radius * std::sin(angle))});
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

// Self-crossing contours of [min_points, max_points] points each, in [-1024, 1024]: the sweep and
// the crossings are exercised, and the triangulation stays small enough for the pairwise checks.
inline scene tangle_scene(std::uint64_t &state, std::uint64_t min_points,
                          std::uint64_t max_points) {
    scene s;
    const std::uint64_t contours = 1 + next_draw(state) % 3;
    for (std::uint64_t c = 0; c < contours; ++c) {
        const std::uint64_t n = min_points + next_draw(state) % (max_points - min_points + 1);
        for (std::uint64_t i = 0; i < n; ++i) {
            const auto x = static_cast<std::int64_t>(next_draw(state) % 2049) - 1024;
            const auto y = static_cast<std::int64_t>(next_draw(state) % 2049) - 1024;
            s.points.push_back(gltfx_vec2_world{static_cast<double>(x), static_cast<double>(y)});
        }
        s.ends.push_back(static_cast<std::uint32_t>(s.points.size()));
    }
    return s;
}

} // namespace glintfx::test_p7
