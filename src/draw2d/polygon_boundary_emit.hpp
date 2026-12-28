// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_boundary_state.hpp"

// draw2d/polygon_boundary_emit.hpp - R2D-FILL-POLYGON, P5b (D-WP1-0208, D-WP1-0210). Writes the
// boundary from a finished sweep: a piece is kept when the rule paints one of its two sides and not
// the other, and the painted side is the left one when the left winding is filled. Each piece is
// written once, in the order of the pieces, which is piece_before. Pure: no operating system.
namespace glintfx::draw2d {

[[nodiscard]] boundary_status emit_filled_edges(const batch_allocator &allocator,
                                                const boundary_state &state,
                                                glintfx::gltfx_fill_rule rule,
                                                pod_buffer<filled_edge> &filled_edges) noexcept;

} // namespace glintfx::draw2d
