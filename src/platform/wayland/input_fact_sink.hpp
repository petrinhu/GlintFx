// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/time.hpp>

#include "platform/input/input_fact.hpp"

// platform/wayland/input_fact_sink.hpp - WL-KEYBOARD atom 2 (ordem-wl-entrada.md
// section 2.1): where the keyboard and pointer adapters send what they read. Two plain
// function pointers with a context pointer, so the adapters never name the core's
// types beyond input_fact, and a test can point them at a recorder. Both callbacks are
// noexcept because libwayland calls the adapters from its C dispatch (GL-22).

namespace glintfx::platform {

struct input_fact_sink {
    void *context = nullptr;
    void (*deliver)(void *context, std::uint32_t window,
                    const glintfx::input_fact &fact) noexcept = nullptr;
    void (*repeat_changed)(void *context, std::uint32_t rate_per_s,
                           glintfx::gltfx_duration delay) noexcept = nullptr;
};

} // namespace glintfx::platform
