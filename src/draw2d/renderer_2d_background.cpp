// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/renderer_2d_background.hpp"

#include "draw2d/renderer_2d_impl.hpp"

// draw2d/renderer_2d_background.cpp - the forwarders of renderer_2d_background.hpp: each one takes
// the interior of the handle through renderer_2d_internal_access and calls the step's method on it.

namespace glintfx::draw2d {

namespace {

[[nodiscard]] renderer_2d_impl &interior_of(gltfx_renderer_2d &renderer) noexcept {
    return *renderer_2d_internal_access::get(renderer);
}

} // namespace

void begin_background_step(gltfx_renderer_2d &renderer) noexcept {
    interior_of(renderer).begin_background_step();
}

void arm_background(gltfx_renderer_2d &renderer, gltfx_rgba color) noexcept {
    interior_of(renderer).arm_background(color);
}

gltfx_rslt<void> settle_background(gltfx_renderer_2d &renderer) noexcept {
    return interior_of(renderer).settle_background();
}

} // namespace glintfx::draw2d
