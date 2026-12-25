// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <optional>

#include <glintfx/core/quad.hpp>

// draw2d/projective_quad.hpp - R2D-TEXTURE, fatia T4b-A (D-W8-13, D-W8-290, D-W8-455): the weights
// q that make a texture drawn into a free quadrilateral PROJECTIVE, so a straight line of the
// texture stays a straight line on the screen even when the quadrilateral is a trapezoid. Pure: no
// GL, no window, allocates nothing.
//
// THE TECHNIQUE (D-W8-455; learned from N. Reed, "Quadrilateral Interpolation, Part 1", and
// rewritten here, GODS_LAWS.md GL-29): the two triangles of the quadrilateral carry, at each
// corner, the texture coordinate times q and q itself (the vertex of triangle_batch.hpp, T4a); the
// program interpolates the three linearly and divides by the third, which is the projective
// interpolation. With the diagonals from corner 0 to corner 2 and from corner 1 to corner 3
// crossing at the point that lies the fraction s along the first and t along the second, the
// weights are
//   q0 = 1 / (2 (1 - s)),  q1 = 1 / (2 (1 - t)),  q2 = 1 / (2 s),  q3 = 1 / (2 t),
// halved so a parallelogram (s = t = 1/2) gives q = 1 at every corner, the weight every other
// piece already carries. An affine transform keeps s and t, so the weights of the world corners
// are those of the screen corners. One set per quadrilateral, so textured quadrilaterals batch like
// every other piece.
//
// THE CORNERS are the roles of core/quad.hpp, walked once around: top_left (0), top_right (1),
// bottom_right (2), bottom_left (3).
//
// ANY SIZE, ANY PLACE, ANY MIX, DECIDED EXACTLY (T4b-A-fix4, D-W8-551 to D-W8-553): the corners
// come in WORLD units, and a camera zoom can bring a quadrilateral of 1e-170 or of 1e160 world
// units to ordinary pixels, with corners of very different magnitudes in one quadrilateral (one
// near zero, one near the largest double; a sliver a few multiples of the smallest double tall).
// s, 1 - s, t and 1 - t come from five cross products of the corners, each with an exact sign
// and leading digits within 2^-52 of the exact value: in double-double when its certified error
// bound vouches for it, as it does for an ordinary quadrilateral (filtered_cross.hpp,
// T4b-A-FILTER), in wide integers otherwise (exact_cross.hpp). The answer "is there a mapping"
// has no rounding in it, for any finite corners. Each weight 1 / (2 x) is then the ratio of two
// such values rounded once, within 2^-50 of the exact weight (at most 3.26 x 2^-53 by either
// path; a weight that rounds past the largest double is refused). 1 - s and 1 - t are cross
// products of their own, never a subtraction from 1, so a corner next to the crossing keeps its
// weight. One common scale for the whole quadrilateral (T4b-A-fix1 to fix3) rounded the small
// components away when the corners mixed magnitudes, and gave wrong weights without a word; it is
// gone.
//
// NO WEIGHTS (std::nullopt) when the corners define no projective mapping (`degenerate_quad`): the
// diagonals do not cross strictly inside both of them. That is three corners on one line (a
// quadrilateral of zero area is one of these), two edges that cross each other, or a corner that
// points inward (a concave quadrilateral, whose diagonals cross outside one of them: before
// corner 0 or corner 1, s or t below 0; past corner 2 or corner 3, above 1). Also when a value is
// not a finite number, or a weight would not be one (a corner so close to the crossing that
// 1 / (2 s) overflows: the mapping exists, but its weight is not a double).
namespace glintfx::draw2d {

[[nodiscard]] std::optional<std::array<double, 4>>
projective_weights(const glintfx::gltfx_quad_world &corners) noexcept;

// Whether the four corners lie on one line, a quadrilateral of zero area, decided exactly for any
// finite corners (exact_cross.hpp). Such a quadrilateral has no projective mapping, and neither
// does one with only three corners on a line: this answers only the first.
[[nodiscard]] bool quad_lies_on_one_line(const glintfx::gltfx_quad_world &corners) noexcept;

} // namespace glintfx::draw2d
