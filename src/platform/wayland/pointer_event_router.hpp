// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "platform/input/input_target_table.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/pointer_frame.hpp"
#include "platform/wayland/wheel_frame.hpp"

// platform/wayland/pointer_event_router.hpp - WL-POINTER atom 9 (ordem-wl-entrada.md section
// 2.2, rules 8 and 9). Turns the events read from wl_pointer into input facts. It holds no
// protocol type: positions arrive as 24.8 fixed-point integers, so the router builds without
// the Wayland headers and the glue (pointer_adapter.cpp) does the protocol part alone.
// Facts wait in a pointer_frame until frame(); at frame() they go to the window of the
// surface the pointer is over, in arrival order, and the wheel's fact last.

namespace glintfx::platform {

class pointer_event_router {
  public:
    pointer_event_router(const input_target_table &targets, const input_fact_sink &sink) noexcept;

    void enter(std::uintptr_t surface, std::int32_t x_24_8, std::int32_t y_24_8) noexcept;
    // The window is the one that had the mouse; the surface named by the event may be null.
    void leave() noexcept;
    void motion(std::int32_t x_24_8, std::int32_t y_24_8) noexcept;
    void button(std::uint32_t evdev_code, bool pressed) noexcept;
    void axis(std::uint32_t axis, std::int32_t value_24_8) noexcept;
    void axis_discrete(std::uint32_t axis, std::int32_t steps) noexcept;
    void axis_value120(std::uint32_t axis, std::int32_t value120) noexcept;
    void frame() noexcept;
    // The window is being removed: its pending group and wheel are dropped with no delivery (rule
    // 5).
    void forget_window(std::uint32_t window) noexcept;
    // Delivers mouse_left when the pointer is still inside a window, then stops.
    void close() noexcept;

  private:
    void add(const glintfx::input_fact &fact) noexcept;
    void flush() noexcept;

    const input_target_table &m_targets;
    input_fact_sink m_sink;
    pointer_frame m_frame;
    wheel_frame m_wheel;
    std::uintptr_t m_surface = 0;
    bool m_inside = false;
    gltfx_vec2_screen m_position{};
};

} // namespace glintfx::platform
