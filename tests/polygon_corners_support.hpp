// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <optional>
#include <print>
#include <span>
#include <string_view>
#include <vector>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/exact_cross.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_corners.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/polygon_winding.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_corners_support.hpp - R2D-FILL-POLYGON, P5c-1 (Emenda 31). The helpers that
// polygon_corners_test and polygon_corners_cost_test share, moved here from
// polygon_corners_test.cpp (not copied): the case counter, the buffer copy, the boundary and the
// corners of a scene.
namespace glintfx_corners_support {

using glintfx::gltfx_fill_rule;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::boundary_input;
using glintfx::draw2d::boundary_report;
using glintfx::draw2d::boundary_status;
using glintfx::draw2d::corner_report;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::fill_boundary;
using glintfx::draw2d::filled_corner;
using glintfx::draw2d::filled_edge;
using glintfx::draw2d::find_filled_corners;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::point_before;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::release_filled_corners;
using glintfx::draw2d::release_filled_edges;
using glintfx::draw2d::same_point;

inline int g_checks = 0;
inline void count_check(bool ok, std::string_view name) {
    ++g_checks;
    if (!ok) {
        std::println("polygon_corners_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

template <typename T> std::vector<T> copy_of(const pod_buffer<T> &buffer) {
    if (buffer.data == nullptr) {
        return {};
    }
    return std::vector<T>(buffer.data, buffer.data + buffer.size);
}

struct built {
    std::vector<polygon_edge> edges;
    std::vector<polygon_piece> pieces;
};

inline std::vector<filled_edge> boundary_of(const built &b, gltfx_fill_rule rule, bool &ok) {
    pod_buffer<filled_edge> out;
    boundary_report rep{};
    const boundary_input input{std::span<const polygon_piece>{b.pieces.data(), b.pieces.size()},
                               rule};
    ok = fill_boundary(default_batch_allocator(), input, out, rep) == boundary_status::ok;
    std::vector<filled_edge> copy = copy_of(out);
    if (out.data != nullptr) {
        release_filled_edges(default_batch_allocator(), out);
    }
    return copy;
}

struct corner_run {
    boundary_status status = boundary_status::fault;
    std::vector<filled_corner> corners;
    corner_report report{};
};

inline corner_run run_corners(const std::vector<filled_edge> &edges, const batch_allocator &alloc) {
    pod_buffer<filled_corner> out;
    corner_report rep{};
    corner_run r;
    r.status = find_filled_corners(alloc, std::span<const filled_edge>{edges.data(), edges.size()},
                                   out, rep);
    r.report = rep;
    r.corners = copy_of(out);
    if (out.data != nullptr) {
        release_filled_corners(alloc, out);
    }
    return r;
}

inline std::vector<gltfx_vec2_world> points_of(const std::vector<filled_edge> &edges) {
    std::vector<gltfx_vec2_world> pts;
    for (const filled_edge &e : edges) {
        pts.push_back(e.left);
        pts.push_back(e.right);
    }
    std::sort(pts.begin(), pts.end(), point_before);
    std::vector<gltfx_vec2_world> unique;
    for (gltfx_vec2_world p : pts) {
        if (unique.empty() || !same_point(unique.back(), p)) {
            unique.push_back(p);
        }
    }
    return unique;
}

} // namespace glintfx_corners_support
