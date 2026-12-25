// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/polygon_piece.hpp"

// draw2d/polygon_winding.hpp - R2D-FILL-POLYGON, P5 (D-WP1-0209, D-WP1-0224). The winding number of
// a point with respect to the pieces of a swept arrangement, and the decision of the fill rule
// from it. Exact: the side tests go through exact_cross (GL-04). Pure: no allocation, no operating
// system. A point that lies on a piece is not classified here: the caller samples off the edges.
namespace glintfx::draw2d {

// Sum over the pieces of weight times the crossing of the piece's left-to-right edge with a ray
// from `point` (Sunday's rule). Positive for a turn counter-clockwise, as in the outlines.
[[nodiscard]] std::int64_t winding_number(std::span<const polygon_piece> swept_pieces,
                                          glintfx::gltfx_vec2_world point) noexcept;

// True when a point with this winding number is inside under the rule. nonzero: any winding other
// than zero. even_odd: an odd winding, whatever its sign.
[[nodiscard]] bool filled_by_rule(std::int64_t winding, glintfx::gltfx_fill_rule rule) noexcept;

} // namespace glintfx::draw2d
