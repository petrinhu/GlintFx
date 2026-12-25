// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_edges.hpp"

// draw2d/polygon_piece.hpp - R2D-FILL-POLYGON, P4. A piece of an input edge as the sweep keeps it:
// the two ends in canonical order (left is the lexicographically smaller one) and the signed
// direction of the input edge it came from. Two atoms: the type, and the order of pieces, which the
// sweep sorts by and which makes equal pieces adjacent. Pure: no allocation, no operating system.
namespace glintfx::draw2d {

struct polygon_piece {
    glintfx::gltfx_vec2_world left;
    glintfx::gltfx_vec2_world right;
    std::int32_t weight;
};

// True when the two points are equal in every bit the order reads.
[[nodiscard]] bool same_point(glintfx::gltfx_vec2_world p, glintfx::gltfx_vec2_world q) noexcept;

// The piece as the classification of polygon_pair reads it: an edge from left to right.
[[nodiscard]] polygon_edge piece_as_edge(const polygon_piece &piece) noexcept;

// The sweep's order on pieces: by left end, then by right end. Weights do not take part.
[[nodiscard]] bool piece_before(const polygon_piece &a, const polygon_piece &b) noexcept;

} // namespace glintfx::draw2d
