// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/pointer_event_router.hpp"

#include <cstdint>

#include <glintfx/core/time.hpp>

#include "platform/input/pointer_button_number.hpp"

// platform/wayland/pointer_event_router.cpp - see the header. A fixed-point value of 24.8 is
// divided by k_fixed_one to reach the screen units; the screen vector is float, which is
// exact for these magnitudes.

namespace glintfx::platform {

namespace {

constexpr float k_fixed_scale = static_cast<float>(k_fixed_one);

gltfx_vec2_screen to_screen(std::int32_t x_24_8, std::int32_t y_24_8) noexcept {
    return {static_cast<float>(x_24_8) / k_fixed_scale, static_cast<float>(y_24_8) / k_fixed_scale};
}

} // namespace

pointer_event_router::pointer_event_router(const input_target_table &targets,
                                           const input_fact_sink &sink) noexcept
    : m_targets(targets), m_sink(sink) {}

void pointer_event_router::add(const input_fact &fact) noexcept {
    if (!m_frame.add(fact)) {
        flush();
        (void)m_frame.add(fact);
    }
}

void pointer_event_router::flush() noexcept {
    const auto window = m_targets.target_of(m_surface);
    if (window.has_value() && m_sink.deliver != nullptr) {
        for (const input_fact &fact : m_frame.facts()) {
            m_sink.deliver(m_sink.context, *window, fact);
        }
    }
    m_frame.clear();
}

void pointer_event_router::enter(std::uintptr_t surface, std::int32_t x_24_8,
                                 std::int32_t y_24_8) noexcept {
    flush(); // what the old surface had waiting goes to the old window
    m_surface = surface;
    m_inside = true;
    m_position = to_screen(x_24_8, y_24_8);
    input_fact fact{};
    fact.kind = input_fact_kind::mouse_entered;
    fact.logical_position = m_position;
    fact.received_at = gltfx_now();
    add(fact);
}

void pointer_event_router::leave() noexcept {
    input_fact fact{};
    fact.kind = input_fact_kind::mouse_left;
    fact.logical_position = m_position;
    fact.received_at = gltfx_now();
    m_inside = false; // m_surface stays: the frame still goes to the window that had the mouse
    add(fact);
}

void pointer_event_router::motion(std::int32_t x_24_8, std::int32_t y_24_8) noexcept {
    m_position = to_screen(x_24_8, y_24_8);
    input_fact fact{};
    fact.kind = input_fact_kind::mouse_moved;
    fact.logical_position = m_position;
    fact.received_at = gltfx_now();
    add(fact);
}

void pointer_event_router::button(std::uint32_t evdev_code, bool pressed) noexcept {
    // A code with no button number (or above 16 bits) still arrives: as none, with its code (I11).
    const gltfx_mouse_button number =
        evdev_code > 0xFFFFU ? gltfx_mouse_button::none
                             : evdev_button_to_mouse(static_cast<std::uint16_t>(evdev_code));
    input_fact fact{};
    fact.native_code = evdev_code;
    fact.kind =
        pressed ? input_fact_kind::mouse_button_pressed : input_fact_kind::mouse_button_released;
    fact.button = number;
    fact.logical_position = m_position;
    fact.received_at = gltfx_now();
    add(fact);
}

void pointer_event_router::axis(std::uint32_t axis, std::int32_t value_24_8) noexcept {
    m_wheel.add_continuous(axis, value_24_8);
}

void pointer_event_router::axis_discrete(std::uint32_t axis, std::int32_t steps) noexcept {
    m_wheel.add_discrete(axis, steps);
}

void pointer_event_router::axis_value120(std::uint32_t axis, std::int32_t value120) noexcept {
    m_wheel.add_high_resolution(axis, value120);
}

void pointer_event_router::frame() noexcept {
    if (const auto notches = m_wheel.take(); notches.has_value()) {
        input_fact fact{};
        fact.kind = input_fact_kind::wheel_scrolled;
        fact.wheel_notches = *notches;
        fact.logical_position = m_position;
        fact.received_at = gltfx_now();
        add(fact);
    }
    flush();
}

void pointer_event_router::forget_window(std::uint32_t window) noexcept {
    if (m_targets.target_of(m_surface) != window) {
        return;
    }
    m_frame.clear();
    (void)m_wheel.take();
    m_inside = false;
    m_surface = 0;
}

void pointer_event_router::close() noexcept {
    m_frame.clear();
    (void)m_wheel.take();
    if (m_inside) {
        input_fact fact{};
        fact.kind = input_fact_kind::mouse_left;
        fact.logical_position = m_position;
        fact.received_at = gltfx_now();
        add(fact);
        flush();
        m_inside = false;
    }
}

} // namespace glintfx::platform
