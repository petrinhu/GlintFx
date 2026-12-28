// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/easing.hpp>

// core/easing_dispatch.hpp - ANIM-EASING: the choice of the curve by its kind, for an input that
// is already finite and is not an end (easing.cpp checks those first). Internal, not frozen ABI.
namespace glintfx {

[[nodiscard]] double curve_progress(const gltfx_easing &easing, double input) noexcept;

} // namespace glintfx
