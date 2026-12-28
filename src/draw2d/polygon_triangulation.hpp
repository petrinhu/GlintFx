// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once
// draw2d/polygon_triangulation.hpp - R2D-FILL-POLYGON, P7 (Emenda 19). The whole pipeline of one
// polygon call, from its edges to the triangles the card receives: the sweep of P4, the outline
// fill of P5b, the corners of P5c-1, the monotone partition of P5c-2 and the triangulation of P6.
// Every position written is a bit-for-bit copy of a point the sweep produced, and no position is
// recomputed here. The input has already passed the call checks of P2 and P8. Pure: no operating
// system.
#include "draw2d/pod_buffer.hpp"
#include <cstddef>
#include <cstdint>
#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>
#include <span>

namespace glintfx::draw2d {

enum class triangulation_status : std::uint8_t {
    ok,
    too_many_crossings, // the sweep hit its internal ceiling: the call is refused
    out_of_memory,
    fault, // an internal order fault of a stage: must never appear (G6)
};

// What the call reads. The points are the positions after the batch transform, each one a float
// held exactly in a double. The rule has no default: a caller must say it (D-WP1-0209).
struct triangulation_input {
    std::span<const glintfx::gltfx_vec2_world> points;
    std::span<const std::uint32_t> contour_ends;
    // cppcheck-suppress uninitMemberVarNoCtor
    glintfx::gltfx_fill_rule rule;
};

// The cost of the call (Emenda 19, section 4): one parcel per stage, and their exact sum. n is the
// number of edges the sweep reads, k the crossings of the input, and triangles the triangles
// written.
struct triangulation_report {
    std::size_t n = 0;
    std::size_t k = 0;
    std::size_t triangles = 0;
    std::uint64_t crossing_cost = 0; // the comparisons of the sweep (P4)
    std::uint64_t fill_cost = 0;     // the fill of the outline (P5b)
    std::uint64_t corner_cost = 0;   // the corners (P5c-1)
    std::uint64_t monotone_cost = 0; // the monotone partition (P5c-2)
    std::uint64_t triangle_cost = 0; // the triangulation (P6)
    std::uint64_t cost = 0;          // the exact sum of the five parcels
};

// Writes the triangles to `triangle_points`, three positions each, counterclockwise. An ok with no
// triangle is legal and leaves the buffer empty. On any other status the call leaves the buffer
// empty and has given back every block it took, so the allocator counter is where it was.
[[nodiscard]] triangulation_status
triangulate_polygon(const batch_allocator &allocator, const triangulation_input &input,
                    pod_buffer<glintfx::gltfx_vec2_world> &triangle_points,
                    triangulation_report &report) noexcept;

// Gives the block back and leaves the buffer empty.
void release_triangle_points(const batch_allocator &allocator,
                             pod_buffer<glintfx::gltfx_vec2_world> &triangle_points) noexcept;

} // namespace glintfx::draw2d
