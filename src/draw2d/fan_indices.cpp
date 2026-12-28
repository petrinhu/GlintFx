// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/fan_indices.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

// draw2d/fan_indices.cpp - R2D-SHAPES, W9-B STROKE-FAN-ATOM: the bodies of fan_indices.hpp.
namespace glintfx::draw2d {

std::size_t polygon_fan_index_count(std::size_t point_count) noexcept {
    return point_count < 3U ? 0U : 3U * (point_count - 2U);
}

void write_polygon_fan_indices(std::span<std::uint32_t> indices) noexcept {
    const std::size_t triangles = indices.size() / 3U;
    for (std::size_t t = 0U; t < triangles; ++t) {
        indices[3U * t] = 0U;
        indices[(3U * t) + 1U] = static_cast<std::uint32_t>(t + 1U);
        indices[(3U * t) + 2U] = static_cast<std::uint32_t>(t + 2U);
    }
}

std::size_t write_rim_fan_indices(std::size_t rim_count, std::span<std::uint32_t> out) noexcept {
    if (rim_count == 0U || rim_count >= k_largest_index_vertex_count ||
        out.size() / 3U < rim_count) {
        return 0U;
    }
    for (std::size_t k = 0U; k < rim_count; ++k) {
        const std::size_t next = k + 1U == rim_count ? 1U : k + 2U;
        out[3U * k] = 0U;
        out[(3U * k) + 1U] = static_cast<std::uint32_t>(k + 1U);
        out[(3U * k) + 2U] = static_cast<std::uint32_t>(next);
    }
    return 3U * rim_count;
}

} // namespace glintfx::draw2d
