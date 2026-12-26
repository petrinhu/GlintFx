// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "platform/input/input_step.hpp"

namespace glintfx {

// What the public gltfx_input reads: the step of its window.
struct input_impl {
    const input_step *step = nullptr;
};

} // namespace glintfx
