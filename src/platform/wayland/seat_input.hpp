// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "platform/input/input_target_table.hpp"
#include "platform/input/seat_capabilities.hpp"
#include "platform/wayland/default_cursor.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/keyboard_adapter.hpp"
#include "platform/wayland/pointer_adapter.hpp"

// platform/wayland/seat_input.hpp - WL-KEYBOARD atom 5 (ordem-wl-entrada.md section 2.1,
// rule 5). Opens and closes the keyboard and the pointer as the seat's capabilities say, and
// keeps the table that says which surface belongs to which window. The keyboard and the pointer
// share that table; a surface is added when its window is opened and removed before the
// surface is destroyed (rule 5).

struct wl_seat;
struct wl_surface;

namespace glintfx::platform {

class seat_input {
  public:
    explicit seat_input(input_fact_sink sink) noexcept;
    ~seat_input();

    // Pinned: the adapters refer to the table and to the cursor, which are members here.
    seat_input(const seat_input &) = delete;
    seat_input &operator=(const seat_input &) = delete;
    seat_input(seat_input &&) = delete;
    seat_input &operator=(seat_input &&) = delete;

    void attach(wl_seat *seat) noexcept;
    void capabilities_changed(const seat_capabilities &capabilities) noexcept;

    // False only when memory is refused for the surface; the table itself grows on demand.
    [[nodiscard]] bool add_window(wl_surface *surface, std::uint32_t window) noexcept;

    // A window with the focus loses it here, without a delivery.
    void remove_window(wl_surface *surface) noexcept;

    void close() noexcept;

    [[nodiscard]] bool keyboard_open() const noexcept { return m_keyboard.is_open(); }
    [[nodiscard]] bool pointer_open() const noexcept { return m_pointer.is_open(); }

  private:
    input_target_table m_targets;
    default_cursor m_cursor;
    keyboard_adapter m_keyboard;
    pointer_adapter m_pointer;
    wl_seat *m_seat = nullptr;
};

} // namespace glintfx::platform
