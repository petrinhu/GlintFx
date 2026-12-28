// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/vec2.hpp>

// draw2d/polygon_cross_point.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0225, D-WP1-0253). The point where
// two segments cross, as the sweep keeps it: computed in double, then rounded to the nearest single
// precision value in each coordinate. Pure: no allocation, no operating system, no fused
// multiply-add (every glintfx target is built with -ffp-contract=off).
namespace glintfx::draw2d {

// The crossing of a-b and c-d, for a pair that crosses properly (the caller decided that with the
// exact orientation signs). The parameter along a-b is clamped to [0, 1], so a nearly parallel pair
// cannot send the point beyond the first segment's own extent; a zero denominator (only reachable
// through underflow) gives a, the start of the first segment.
[[nodiscard]] glintfx::gltfx_vec2_world crossing_point_single(glintfx::gltfx_vec2_world a,
                                                              glintfx::gltfx_vec2_world b,
                                                              glintfx::gltfx_vec2_world c,
                                                              glintfx::gltfx_vec2_world d) noexcept;

} // namespace glintfx::draw2d
