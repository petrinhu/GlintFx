// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/keyboard_event_router.hpp"

// platform/wayland/keyboard_adapter.hpp - WL-KEYBOARD atom 4 (ordem-wl-entrada.md section 2.1,
// rule 4): the protocol half of the keyboard. It asks the seat for its wl_keyboard, listens to
// its six events and hands each one to keyboard_event_router. The keymap is closed as soon as
// it arrives, without being read (rule 4, keymap).

struct wl_seat;
struct wl_surface;
struct wl_array;
struct wl_keyboard;
struct wl_keyboard_listener;

namespace glintfx::platform {

class keyboard_adapter {
  public:
    keyboard_adapter(const input_target_table &targets, const input_fact_sink &sink) noexcept;
    ~keyboard_adapter();

    // Pinned: the listener's user data is this object.
    keyboard_adapter(const keyboard_adapter &) = delete;
    keyboard_adapter &operator=(const keyboard_adapter &) = delete;
    keyboard_adapter(keyboard_adapter &&) = delete;
    keyboard_adapter &operator=(keyboard_adapter &&) = delete;

    // Gets the seat's keyboard and listens to it. Nothing happens when already open.
    void open(wl_seat *seat) noexcept;

    // Delivers focus_lost when a window has the focus, then releases the keyboard.
    void close() noexcept;

    [[nodiscard]] bool is_open() const noexcept { return m_keyboard != nullptr; }

    // Forwards rule 5 to the router: a removed window loses the focus without a delivery.
    void forget_window(std::uint32_t window) noexcept { m_router.forget_window(window); }

  private:
    // The six events of a wl_keyboard. Static: libwayland calls them with this object as data.
    static void on_keymap(void *data, wl_keyboard *keyboard, std::uint32_t format, int fd,
                          std::uint32_t size) noexcept;
    static void on_enter(void *data, wl_keyboard *keyboard, std::uint32_t serial,
                         wl_surface *surface, wl_array *keys) noexcept;
    static void on_leave(void *data, wl_keyboard *keyboard, std::uint32_t serial,
                         wl_surface *surface) noexcept;
    static void on_key(void *data, wl_keyboard *keyboard, std::uint32_t serial, std::uint32_t time,
                       std::uint32_t key, std::uint32_t state) noexcept;
    static void on_modifiers(void *data, wl_keyboard *keyboard, std::uint32_t serial,
                             std::uint32_t depressed, std::uint32_t latched, std::uint32_t locked,
                             std::uint32_t group) noexcept;
    static void on_repeat_info(void *data, wl_keyboard *keyboard, std::int32_t rate,
                               std::int32_t delay) noexcept;

    [[nodiscard]] static const wl_keyboard_listener &listener() noexcept;

    keyboard_event_router m_router;
    wl_keyboard *m_keyboard = nullptr;
    std::uint32_t m_version = 0;
};

} // namespace glintfx::platform
