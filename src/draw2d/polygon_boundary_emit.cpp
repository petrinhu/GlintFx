// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_boundary_emit.hpp"

#include <cstddef>

#include "draw2d/polygon_winding.hpp"

namespace glintfx::draw2d {

boundary_status emit_filled_edges(const batch_allocator &allocator, const boundary_state &state,
                                  glintfx::gltfx_fill_rule rule,
                                  pod_buffer<filled_edge> &filled_edges) noexcept {
    for (std::size_t i = 0; i < state.piece_count; ++i) {
        const polygon_piece &piece = state.view.segs[i];
        // The left side is the one at the piece's weight above the right side (below + weight).
        const std::int64_t right_winding = state.below.data[i];
        const std::int64_t left_winding = right_winding + piece.weight;
        const bool filled_left = filled_by_rule(left_winding, rule);
        if (filled_left == filled_by_rule(right_winding, rule)) {
            continue;
        }
        if (!ensure_room(allocator, filled_edges, 1)) {
            return boundary_status::out_of_memory;
        }
        filled_edges.data[filled_edges.size++] = filled_edge{piece.left, piece.right, filled_left};
    }
    return boundary_status::ok;
}

} // namespace glintfx::draw2d
