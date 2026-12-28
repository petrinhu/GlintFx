// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/easing.hpp>

// core/easing_steps.hpp - ANIM-EASING: the steps() curve, CSS Level 1 section 2.3.1, without the
// before flag (the progress function never has one; docs/reviews/auditoria-api-easing.md,
// section 3.3). Internal, not frozen ABI. `easing` must be a valid steps() value
// (easing_validation.cpp).
namespace glintfx {

[[nodiscard]] double steps_progress(const gltfx_easing &easing, double input) noexcept;

} // namespace glintfx
