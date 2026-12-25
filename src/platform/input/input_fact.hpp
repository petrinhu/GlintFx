// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/input_fact.hpp - atom 5 of INPUT-SEQUENCE-CORE: the message from the system
// adapter to the core. It names no system type; the adapter fills it and the core reads it.
// A plain value, so it is copied without allocation.

namespace glintfx {

enum class input_fact_kind : std::uint8_t {
    key_pressed,
    key_released,
    key_repeat_requested,
    focus_gained,
    focus_lost,
    mouse_entered,
    mouse_left,
    mouse_moved,
    mouse_button_pressed,
    mouse_button_released,
    wheel_scrolled,
    mouse_capture_lost,
};

struct input_fact {
    input_fact_kind kind{};
    gltfx_physical_key key = gltfx_physical_key::unknown;
    gltfx_mouse_button button = gltfx_mouse_button::none;
    std::uint32_t native_code = 0;
    std::uint8_t modifier_bits = 0;
    gltfx_vec2_screen pixel_position{};
    gltfx_vec2_screen logical_position{};
    gltfx_vec2_screen wheel_notches{};
    gltfx_time_point received_at{};
    bool canceled = false;
};

} // namespace glintfx
