// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// draw2d/polygon_triangulation.cpp - R2D-FILL-POLYGON, P7 (Emenda 19). The pipeline of one call,
// stage by stage, with one work struct and one release path (every exit gives back every block).
#include "draw2d/polygon_triangulation.hpp"

#include "draw2d/monotone_triangles.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_corners.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_monotone.hpp"
#include "draw2d/polygon_piece.hpp"

namespace glintfx::draw2d {
namespace {

// The blocks of one call. Each stage writes into one of them; release_work gives back all of them.
struct triangulation_work {
    batch_allocator allocator{nullptr, nullptr};
    pod_buffer<polygon_edge> edges;
    pod_buffer<polygon_piece> swept;
    pod_buffer<filled_edge> filled;
    pod_buffer<filled_corner> corners;
    monotone_set monotone;
    pod_buffer<std::uint32_t> region_tris;
};

template <typename Element>
void drop(const batch_allocator &allocator, pod_buffer<Element> &buffer) noexcept {
    allocator.release(buffer.data);
    buffer = {};
}

void release_work(triangulation_work &w) noexcept {
    drop(w.allocator, w.edges);
    drop(w.allocator, w.swept);
    release_filled_edges(w.allocator, w.filled);
    release_filled_corners(w.allocator, w.corners);
    release_monotone_set(w.allocator, w.monotone);
    release_region_triangles(w.allocator, w.region_tris);
}

triangulation_status from_crossings(crossing_status s) noexcept {
    switch (s) {
    case crossing_status::ok:
        return triangulation_status::ok;
    case crossing_status::too_many_crossings:
        return triangulation_status::too_many_crossings;
    case crossing_status::out_of_memory:
        return triangulation_status::out_of_memory;
    }
    return triangulation_status::fault;
}

triangulation_status from_boundary(boundary_status s) noexcept {
    switch (s) {
    case boundary_status::ok:
        return triangulation_status::ok;
    case boundary_status::out_of_memory:
        return triangulation_status::out_of_memory;
    case boundary_status::fault:
        return triangulation_status::fault;
    }
    return triangulation_status::fault;
}

// The edges, then the sweep of P4. Its refusal is the only refusal the sweep has.
triangulation_status run_sweep(triangulation_work &w, const triangulation_input &in,
                               triangulation_report &rep) noexcept {
    if (!build_polygon_edges(w.allocator, in.points, in.contour_ends, w.edges)) {
        return triangulation_status::out_of_memory;
    }
    rep.n = w.edges.size;
    crossing_report cr;
    const crossing_status s = split_polygon_edges(w.allocator, w.edges, w.swept, cr);
    rep.k = cr.input_crossings;
    rep.crossing_cost = cr.comparisons;
    return from_crossings(s);
}

triangulation_status run_boundary(triangulation_work &w, const triangulation_input &in,
                                  triangulation_report &rep) noexcept {
    const boundary_input bi{std::span<const polygon_piece>{w.swept.data, w.swept.size}, in.rule};
    boundary_report br;
    const boundary_status s = fill_boundary(w.allocator, bi, w.filled, br);
    rep.fill_cost = br.cost;
    return from_boundary(s);
}

triangulation_status run_corners(triangulation_work &w, triangulation_report &rep) noexcept {
    corner_report cr;
    const boundary_status s = find_filled_corners(
        w.allocator, std::span<const filled_edge>{w.filled.data, w.filled.size}, w.corners, cr);
    rep.corner_cost = cr.cost;
    return from_boundary(s);
}

triangulation_status run_monotone(triangulation_work &w, triangulation_report &rep) noexcept {
    const monotone_input mi{std::span<const filled_edge>{w.filled.data, w.filled.size},
                            std::span<const filled_corner>{w.corners.data, w.corners.size}};
    monotone_report mr;
    const boundary_status s = partition_monotone(w.allocator, mi, w.monotone, mr);
    rep.monotone_cost = mr.cost;
    return from_boundary(s);
}

triangulation_status run_triangles(triangulation_work &w, triangulation_report &rep) noexcept {
    triangle_report tr;
    const boundary_status s = triangulate_monotone(w.allocator, w.monotone, w.region_tris, tr);
    rep.triangle_cost = tr.cost;
    rep.triangles = tr.triangles;
    return from_boundary(s);
}

// Runs the stages in order; the first refusal stops the run, and the later parcels stay zero.
triangulation_status run_pipeline(triangulation_work &w, const triangulation_input &in,
                                  triangulation_report &rep) noexcept {
    triangulation_status s = run_sweep(w, in, rep);
    if (s != triangulation_status::ok) {
        return s;
    }
    s = run_boundary(w, in, rep);
    if (s != triangulation_status::ok) {
        return s;
    }
    s = run_corners(w, rep);
    if (s != triangulation_status::ok) {
        return s;
    }
    s = run_monotone(w, rep);
    if (s != triangulation_status::ok) {
        return s;
    }
    return run_triangles(w, rep);
}

// Copies each triangle corner as the position of its point: a copy, never a new point.
triangulation_status emit_points(const triangulation_work &w,
                                 pod_buffer<gltfx_vec2_world> &triangle_points) noexcept {
    if (!ensure_room(w.allocator, triangle_points, w.region_tris.size)) {
        return triangulation_status::out_of_memory;
    }
    for (std::size_t i = 0; i < w.region_tris.size; ++i) {
        const std::uint32_t index = w.region_tris.data[i];
        triangle_points.data[triangle_points.size++] = w.monotone.monotone_points.data[index].at;
    }
    return triangulation_status::ok;
}

std::uint64_t sum_of_parcels(const triangulation_report &rep) noexcept {
    return rep.crossing_cost + rep.fill_cost + rep.corner_cost + rep.monotone_cost +
           rep.triangle_cost;
}

} // namespace

triangulation_status triangulate_polygon(const batch_allocator &allocator,
                                         const triangulation_input &input,
                                         pod_buffer<gltfx_vec2_world> &triangle_points,
                                         triangulation_report &report) noexcept {
    triangulation_work w{};
    w.allocator = allocator;
    report = triangulation_report{};
    triangulation_status status = run_pipeline(w, input, report);
    if (status == triangulation_status::ok) {
        status = emit_points(w, triangle_points);
    }
    if (status != triangulation_status::ok) {
        release_triangle_points(allocator, triangle_points);
    }
    report.cost = sum_of_parcels(report);
    release_work(w);
    return status;
}

void release_triangle_points(const batch_allocator &allocator,
                             pod_buffer<gltfx_vec2_world> &triangle_points) noexcept {
    drop(allocator, triangle_points);
}

} // namespace glintfx::draw2d
