// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>

// core/easing_bezier.hpp - ANIM-EASING: the cubic-bezier() curve with control points
// (x1, y1), (x2, y2), from P0 = (0, 0) to P3 = (1, 1). Internal, not frozen ABI.
// `points` is {x1, y1, x2, y2}; x1 and x2 are in [0, 1] (checked by easing_validation.cpp).
namespace glintfx {

// The progress for any input: solved inside [0, 1], extended by the tangent outside it.
[[nodiscard]] double bezier_progress(const std::array<double, 4> &points, double input) noexcept;

// The two outside branches, CSS Level 1 section 2.2.1 (easing_bezier_extension.cpp).
[[nodiscard]] double bezier_below_zero(const std::array<double, 4> &points, double input) noexcept;
[[nodiscard]] double bezier_above_one(const std::array<double, 4> &points, double input) noexcept;

} // namespace glintfx
