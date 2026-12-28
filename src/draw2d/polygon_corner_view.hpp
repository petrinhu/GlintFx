// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <span>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_piece.hpp"

// draw2d/polygon_corner_view.hpp - R2D-FILL-POLYGON, P5c-1 (Emenda 15). The boundary's edges read
// as the polygon_piece view that the sweep predicates take: the same two ends, copied, with weight
// +1 when the left side is painted and -1 when it is not. Nothing new is computed: the predicates
// of the sweep read the view, and the ids of the view are the indices of the filled edges.
namespace glintfx::draw2d {

// Fills `view` with one piece per filled edge. False when the allocator refused; the buffer is then
// left as it was.
[[nodiscard]] bool build_corner_view(const batch_allocator &allocator,
                                     std::span<const filled_edge> filled_edges,
                                     pod_buffer<polygon_piece> &view) noexcept;

} // namespace glintfx::draw2d
