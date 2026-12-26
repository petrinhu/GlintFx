// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string_view>

// draw2d/clip_shape_glsl.hpp - R2D-CLIP-SHAPE, slice F3b2: the GLSL 330 core text of the clip
// coverage. It is one fragment-side snippet, spliced into the clip variant of the programs (a
// `#define` after `#version`, plan §4, option (a)). It declares the uniform block `clip_block` of
// clip_shape_buffer.hpp and the function `clip_coverage`, which returns the product of the coverage
// of every shape of the chain at a pixel centre. Internal, not frozen ABI.
//
// THE RULES THE SNIPPET OBEYS (checked by tests/clip_shape_glsl_test.cpp, and by the pixel proof of
// F5 in the container):
//   - no derivative (fwidth, dFdx, dFdy, textureGrad, texture) inside the clip code;
//   - every loop of the clip code has a constant bound: the shape loop has the literal 64 (the
//     shape capacity); the ellipse root is found with a FIXED count of bisection steps, bounded by
//     k_clip_steps, whose value the snippet receives from the C++ constant below;
//   - the snippet adds no discard of its own; the caller multiplies its coverage into the colour
//     after every texture read and before the stencil discard and the sRGB encoding.

namespace glintfx::draw2d {

// The fixed bisection count of the ellipse distance (R2D-CLIP-SHAPE F3b2). Sources for the choice:
// Geometric Tools, DistancePointEllipseEllipsoid (section 2.8, the robust root finders, bisection
// first); Inigo Quilez, ellipsedist (Newton, five steps, no proof, so not chosen); Guo et al., ICPR
// poster on a convergent point-to-ellipse iteration (Newton from a good start, proof of
// convergence). The number is confirmed by the F5 tolerance against the F1 coverage (the value of
// the plan).
inline constexpr int k_clip_steps = 64;

[[nodiscard]] std::string_view clip_shape_glsl_source() noexcept;

} // namespace glintfx::draw2d
