// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "platform/wayland/default_cursor.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/pointer_event_router.hpp"

// platform/wayland/pointer_adapter.hpp - WL-POINTER atom 9 (ordem-wl-entrada.md section 2.2,
// rules 8, 9 and 10). The protocol half of the pointer: it asks the seat for its wl_pointer,
// listens to the ten events a version-8 pointer sends, and hands each one to the router. On
// every enter it asks the default cursor for the arrow, with that enter's serial. Versions
// below 5 have no frame event, so each event is delivered at once.

struct wl_pointer;
struct wl_seat;
struct wl_surface;
struct wl_pointer_listener;

namespace glintfx::platform {

class pointer_adapter {
  public:
    pointer_adapter(const input_target_table &targets, const input_fact_sink &sink,
                    default_cursor &cursor) noexcept;
    ~pointer_adapter();

    // Pinned: the listener's user data is this object.
    pointer_adapter(const pointer_adapter &) = delete;
    pointer_adapter &operator=(const pointer_adapter &) = delete;
    pointer_adapter(pointer_adapter &&) = delete;
    pointer_adapter &operator=(pointer_adapter &&) = delete;

    // Gets the seat's pointer and listens to it. Nothing happens when already open.
    void open(wl_seat *seat) noexcept;

    // Delivers mouse_left if the pointer is inside, then releases the pointer.
    void close() noexcept;

    [[nodiscard]] bool is_open() const noexcept { return m_pointer != nullptr; }

    // The window is being removed: the pointer forgets its state without a delivery (rule 5).
    void forget_window(std::uint32_t window) noexcept { m_router.forget_window(window); }

  private:
    // The ten events of a version-8 wl_pointer, each forwarding to the router. Static because
    // libwayland calls them with the user data, which is this object.
    static void on_enter(void *data, wl_pointer *pointer, std::uint32_t serial, wl_surface *surface,
                         std::int32_t x, std::int32_t y) noexcept;
    static void on_leave(void *data, wl_pointer *pointer, std::uint32_t serial,
                         wl_surface *surface) noexcept;
    static void on_motion(void *data, wl_pointer *pointer, std::uint32_t time, std::int32_t x,
                          std::int32_t y) noexcept;
    static void on_button(void *data, wl_pointer *pointer, std::uint32_t serial, std::uint32_t time,
                          std::uint32_t button, std::uint32_t state) noexcept;
    static void on_axis(void *data, wl_pointer *pointer, std::uint32_t time, std::uint32_t axis,
                        std::int32_t value) noexcept;
    static void on_frame(void *data, wl_pointer *pointer) noexcept;
    static void on_axis_source(void *data, wl_pointer *pointer, std::uint32_t source) noexcept;
    static void on_axis_stop(void *data, wl_pointer *pointer, std::uint32_t time,
                             std::uint32_t axis) noexcept;
    static void on_axis_discrete(void *data, wl_pointer *pointer, std::uint32_t axis,
                                 std::int32_t steps) noexcept;
    static void on_axis_value120(void *data, wl_pointer *pointer, std::uint32_t axis,
                                 std::int32_t value120) noexcept;

    [[nodiscard]] static const wl_pointer_listener &listener() noexcept;
    void after_event() noexcept;

    pointer_event_router m_router;
    default_cursor &m_cursor;
    wl_pointer *m_pointer = nullptr;
    std::uint32_t m_version = 0;
};

} // namespace glintfx::platform
