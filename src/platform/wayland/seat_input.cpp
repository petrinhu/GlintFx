// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/seat_input.hpp"

#include <cstdint>

// platform/wayland/seat_input.cpp - see the header. The surface key is the surface's address,
// the same key the adapters read from the events, so a window found by one is found by the other.

namespace glintfx::platform {

namespace {

std::uintptr_t key_of(const wl_surface *surface) noexcept {
    return reinterpret_cast<std::uintptr_t>(surface);
}

} // namespace

seat_input::seat_input(const input_fact_sink &sink) noexcept : seat_input(sink, nullptr, nullptr) {}

seat_input::seat_input(input_fact_sink sink, input_target_table::reserve_probe probe,
                       void *probe_context) noexcept
    : m_targets(probe, probe_context), m_keyboard(m_targets, sink),
      m_pointer(m_targets, sink, m_cursor) {}

seat_input::~seat_input() { close(); }

void seat_input::attach(wl_seat *seat) noexcept { m_seat = seat; }

void seat_input::open_cursor(wayland_display_adapter &display, wl_compositor *compositor) noexcept {
    m_cursor.open(display, compositor);
}

void seat_input::capabilities_changed(const seat_capabilities &capabilities) noexcept {
    if (m_seat == nullptr) {
        return;
    }
    if (capabilities.has_capability(seat_capability::keyboard)) {
        m_keyboard.open(m_seat);
    } else {
        m_keyboard.close();
    }
    if (capabilities.has_capability(seat_capability::pointer)) {
        m_pointer.open(m_seat);
    } else {
        m_pointer.close();
    }
}

bool seat_input::add_window(wl_surface *surface, std::uint32_t window) noexcept {
    const std::uintptr_t key = key_of(surface);
    return m_targets.bind(key, window); // false only when memory is refused
}

void seat_input::remove_window(wl_surface *surface) noexcept {
    const std::uintptr_t key = key_of(surface);
    if (const auto window = m_targets.target_of(key); window.has_value()) {
        m_keyboard.forget_window(*window);
        m_pointer.forget_window(*window);
    }
    m_targets.unbind(key);
}

void seat_input::close() noexcept {
    m_keyboard.close();
    m_pointer.close();
    m_cursor.close();
    m_seat = nullptr;
}

} // namespace glintfx::platform
