// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_edges.hpp"

// draw2d/polygon_pair.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0207, D-WP1-0215). What two edges do to
// each other, decided EXACTLY on their stored positions (exact_cross, GL-04), and the points that
// the sweep must split them at. Pure: no allocation, no operating system.
//
// The unit that the floor of D-WP1-0215 counts is decided here: a proper crossing of two edges
// counts once; an endpoint of one edge that lies strictly inside the other counts once (a touch);
// the start and the end of a collinear overlap that fall strictly inside the other edge count once
// each. Two edges that share an endpoint and nothing else count nothing.
namespace glintfx::draw2d {

// One split the pair asks for: `point` goes into edge `target` (0 is the first edge, 1 the second).
struct pair_split {
    std::uint32_t target = 0;
    glintfx::gltfx_vec2_world point{};
};

// `counted` is the unit above (0, 1 or 2). `split_count` is how many splits follow in `splits`: 2
// for a proper crossing (both edges are split at the same rounded point), 1 for a touch, 0 to 2 for
// an overlap, one per endpoint that falls inside the other edge.
struct pair_outcome {
    std::uint32_t counted = 0;
    std::uint32_t split_count = 0;
    pair_split splits[2]{};
};

// Decides what `first` and `second` do to each other. Both are non-degenerate (P3 drops the zero
// length edges), with finite coordinates.
[[nodiscard]] pair_outcome classify_pair(const polygon_edge &first,
                                         const polygon_edge &second) noexcept;

} // namespace glintfx::draw2d
