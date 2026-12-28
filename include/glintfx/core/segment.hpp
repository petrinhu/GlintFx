// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/vec2.hpp>

// core/segment.hpp. A straight segment in WORLD space: its two
// ends. A value type, like gltfx_rect_world: the layout is the contract
// (GODS_LAWS.md GL-19, GL-26). Pure geometry, no drawing, no GL, no operating
// system.

namespace glintfx {

struct gltfx_segment_world {
    gltfx_vec2_world start;
    gltfx_vec2_world end;
};

} // namespace glintfx
