// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/easing.hpp>
#include <glintfx/core/err.hpp>

// core/easing_validation.hpp - ANIM-EASING. The refusals of gltfx_easing_cubic_bezier() and
// gltfx_easing_steps(), each one named by the field it refuses
// (docs/reviews/auditoria-api-easing.md, section 3.5). Internal, not frozen ABI; pure: no state, no
// allocation, no operating system.
namespace glintfx {

// x1 and x2 must be in [0, 1]; y1 and y2 must be finite. Checked in that order.
[[nodiscard]] gltfx_rslt<void> validate_cubic_bezier(double x1, double y1, double x2,
                                                     double y2) noexcept;

// steps is at least one, and at least two with jump_none; jump is one of the four known jumps.
[[nodiscard]] gltfx_rslt<void> validate_steps(std::uint32_t steps, gltfx_easing_jump jump) noexcept;

} // namespace glintfx
