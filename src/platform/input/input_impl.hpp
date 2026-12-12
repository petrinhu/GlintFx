// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include <glintfx/core/err.hpp>

#include "platform/input/input_step.hpp"

namespace glintfx {

// What the public gltfx_input reads: the step of its window, and the system's answer for the
// button count, which is asked at each call and never kept.
struct input_impl {
    const input_step *step = nullptr;
    gltfx_rslt<std::uint32_t> (*button_count)() noexcept = nullptr;
};

} // namespace glintfx
