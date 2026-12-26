// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "draw2d/quad_vertices.hpp"

// draw2d/convex_fringe.hpp - R2D-EDGE-SMOOTHING, fatia E1: the band of one ANTI-ALIASED edge of a
// closed convex outline, on the SCREEN, in pixels (auditoria-api-edge-smoothing.md, §2.1 to §2.3).
// Pure: no GL, no window, allocates nothing; the caller gives the storage.
//
// THE BAND is `h` = 0.5 px on each side of the true edge. Its inner vertices carry the colour's
// coverage (1, or r / h for a thin shape), its outer vertices carry 0; the card interpolates the
// coverage linearly, and the ramp is the exact one for a straight edge. The triangles are CCW.
namespace glintfx::draw2d {

struct fringe_vertex {
    pixel_position_wide position{};
    double coverage = 0.0; // 1 at the inner side, 0 at the outer side (r / h for a thin shape)
};

struct fringe_counts {
    std::size_t vertices = 0;
    std::size_t indices = 0;
};

// The most a closed convex outline of `point_count` points can need: 3n vertices and
// 3 (4n - 2) indices.
[[nodiscard]] fringe_counts convex_fringe_capacity(std::size_t point_count) noexcept;

// Writes the fringe of one closed convex outline and returns how much it wrote. Writes nothing and
// returns {0, 0} for an outline of zero area, and for storage smaller than the capacity. Every
// corner that is reflex in the doubles given is dropped first. For an outline that is convex, such
// a corner is only rounding: the dropped point lies within the rounding of its coordinates, about
// one ulp, from the chord of its neighbours. Measured in the test sweeps for random convex outlines
// up to 1e6 px from the origin: at most 4e-12 px at 1e5 px and 2e-11 px at 1e6 px. An outline that
// is not convex is outside the contract.
[[nodiscard]] fringe_counts write_convex_fringe(std::span<const pixel_position_wide> outline,
                                                std::span<fringe_vertex> vertices,
                                                std::span<std::uint32_t> indices) noexcept;

} // namespace glintfx::draw2d
