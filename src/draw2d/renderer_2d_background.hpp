// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/color.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>

// draw2d/renderer_2d_background.hpp - APP-RUN 2b, criterion 4c: the background of one step of the
// application, reached from app/ through this internal header only. Never exported, never part of
// renderer_2d.hpp. The state lives in renderer_2d_impl; these functions only forward to it.
//
// The order within a step: begin_background_step() before the step's events; arm_background()
// before on_render; settle_background() at present(), before the loop presents the frame.

namespace glintfx::draw2d {

void begin_background_step(gltfx_renderer_2d &renderer) noexcept;
void arm_background(gltfx_renderer_2d &renderer, gltfx_rgba color) noexcept;
[[nodiscard]] gltfx_rslt<void> settle_background(gltfx_renderer_2d &renderer) noexcept;

} // namespace glintfx::draw2d
