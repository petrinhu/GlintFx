// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_winding.hpp"

#include "draw2d/exact_cross.hpp"

namespace glintfx::draw2d {
namespace {

// +1 when `point` is strictly left of the directed line from `from` to `to`, -1 when strictly
// right, 0 when on it. Exact (exact_cross, GL-04).
int side_of_line(glintfx::gltfx_vec2_world from, glintfx::gltfx_vec2_world to,
                 glintfx::gltfx_vec2_world point) noexcept {
    return exact_cross(from, to, from, point).sign;
}

// Sunday's rule for one directed edge: +1 when it crosses the ray upward with the point on its
// left, -1 when it crosses downward with the point on its right, 0 otherwise. The half-open test
// on y (from.y <= point.y < to.y) counts a vertex shared by two edges once.
int edge_crossing(glintfx::gltfx_vec2_world from, glintfx::gltfx_vec2_world to,
                  glintfx::gltfx_vec2_world point) noexcept {
    if (from.y <= point.y) {
        if (to.y > point.y && side_of_line(from, to, point) > 0) {
            return 1;
        }
        return 0;
    }
    if (to.y <= point.y && side_of_line(from, to, point) < 0) {
        return -1;
    }
    return 0;
}

} // namespace

std::int64_t winding_number(std::span<const polygon_piece> swept_pieces,
                            glintfx::gltfx_vec2_world point) noexcept {
    std::int64_t total = 0;
    for (const polygon_piece &piece : swept_pieces) {
        // The piece runs left to right; its weight is the net signed count of input edges on it,
        // so its contribution is the weight times the crossing of the left-to-right direction.
        total +=
            static_cast<std::int64_t>(piece.weight) * edge_crossing(piece.left, piece.right, point);
    }
    return total;
}

bool filled_by_rule(std::int64_t winding, glintfx::gltfx_fill_rule rule) noexcept {
    if (rule == glintfx::gltfx_fill_rule::even_odd) {
        return winding % 2 != 0;
    }
    return winding != 0;
}

} // namespace glintfx::draw2d
