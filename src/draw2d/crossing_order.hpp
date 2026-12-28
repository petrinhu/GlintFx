// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/vec2.hpp>

// draw2d/crossing_order.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0283). The exact order that the sweep of
// the first phase needs: where two segments cross, and how that crossing sits against another
// crossing, against a stored point, and against the other edges at an event abscissa. Every answer
// is a sign (-1, 0 or +1), decided with no rounding: a certified filter first, and an exact
// computation in whole integers (draw2d/wide_int.hpp) when the filter does not vouch for the sign.
// Points are ordered as point_before orders them: by x, then by y. Pure: no allocation, no
// operating system, no fused multiply-add (GL-04).
//
// PRECONDITIONS, the caller's to keep: each pair of segments is not parallel (the crossing exists
// and is unique), and the first comparison of compare_edges_at_x has a segment that is not
// vertical.
namespace glintfx::draw2d {

// Sign of (the crossing of a-b and c-d) minus (the crossing of e-f and g-h), in point_before order.
[[nodiscard]] int compare_crossing_points(glintfx::gltfx_vec2_world a, glintfx::gltfx_vec2_world b,
                                          glintfx::gltfx_vec2_world c, glintfx::gltfx_vec2_world d,
                                          glintfx::gltfx_vec2_world e, glintfx::gltfx_vec2_world f,
                                          glintfx::gltfx_vec2_world g,
                                          glintfx::gltfx_vec2_world h) noexcept;

// Sign of (the crossing of a-b and c-d) minus p, in point_before order.
[[nodiscard]] int compare_crossing_to_point(glintfx::gltfx_vec2_world a,
                                            glintfx::gltfx_vec2_world b,
                                            glintfx::gltfx_vec2_world c,
                                            glintfx::gltfx_vec2_world d,
                                            glintfx::gltfx_vec2_world p) noexcept;

// Sign of (the height of a-b at abscissa p.x) minus (the height of c-d at p.x). a.x != b.x.
[[nodiscard]] int compare_edges_at_x(glintfx::gltfx_vec2_world a, glintfx::gltfx_vec2_world b,
                                     glintfx::gltfx_vec2_world c, glintfx::gltfx_vec2_world d,
                                     glintfx::gltfx_vec2_world p) noexcept;

// Side of the crossing of s and t (s = s_left..s_right, t = t_left..t_right) against the line of u
// (u_left..u_right): sign of the orientation of the crossing point relative to u, +1 left of u's
// direction, -1 right of it, 0 on it. Degree 4. When the crossing lies on u itself (u is s or t),
// the answer is 0. Preconditions: s and t are not parallel; u is not degenerate.
[[nodiscard]] int
side_of_crossing(glintfx::gltfx_vec2_world s_left, glintfx::gltfx_vec2_world s_right,
                 glintfx::gltfx_vec2_world t_left, glintfx::gltfx_vec2_world t_right,
                 glintfx::gltfx_vec2_world u_left, glintfx::gltfx_vec2_world u_right) noexcept;

} // namespace glintfx::draw2d
