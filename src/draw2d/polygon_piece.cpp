// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_piece.hpp"

namespace glintfx::draw2d {

bool same_point(glintfx::gltfx_vec2_world p, glintfx::gltfx_vec2_world q) noexcept {
    return p.x == q.x && p.y == q.y;
}

polygon_edge piece_as_edge(const polygon_piece &piece) noexcept {
    return polygon_edge{piece.left, piece.right};
}

bool piece_before(const polygon_piece &a, const polygon_piece &b) noexcept {
    if (!same_point(a.left, b.left)) {
        return point_before(a.left, b.left);
    }
    return point_before(a.right, b.right);
}

} // namespace glintfx::draw2d
