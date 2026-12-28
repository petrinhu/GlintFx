// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_corner_view.hpp"

namespace glintfx::draw2d {

bool build_corner_view(const batch_allocator &allocator, std::span<const filled_edge> filled_edges,
                       pod_buffer<polygon_piece> &view) noexcept {
    if (!ensure_room(allocator, view, filled_edges.size())) {
        return false;
    }
    for (const filled_edge &edge : filled_edges) {
        view.data[view.size++] = polygon_piece{edge.left, edge.right, edge.filled_on_left ? 1 : -1};
    }
    return true;
}

} // namespace glintfx::draw2d
