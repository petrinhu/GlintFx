// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// platform/wayland/cursor_shape.hpp - WL-POINTER atom 11 (ordem-wl-entrada.md section 2.2):
// asks the compositor for its default cursor shape through cursor-shape-v1. Which of the two
// variants is compiled is decided by CMake, from the XML on the build machine:
// cursor_shape_protocol.cpp when it exists, cursor_shape_absent.cpp when it does not. Both
// define exactly this class, and the absent one never succeeds, so a caller just falls back.

struct wl_pointer;
struct wp_cursor_shape_manager_v1;
struct wp_cursor_shape_device_v1;

namespace glintfx::platform {

class wayland_display_adapter;

class cursor_shape {
  public:
    cursor_shape() noexcept = default;
    // Releases the device and the manager; both variants define close().
    ~cursor_shape() { close(); }

    // Pinned: the device object is tied to one pointer and to this manager.
    cursor_shape(const cursor_shape &) = delete;
    cursor_shape &operator=(const cursor_shape &) = delete;
    cursor_shape(cursor_shape &&) = delete;
    cursor_shape &operator=(cursor_shape &&) = delete;

    // False when the compositor does not announce wp_cursor_shape_manager_v1, or when this
    // build has no cursor-shape variant. Nothing is sent in that case.
    [[nodiscard]] bool open(wayland_display_adapter &display) noexcept;

    // Asks for the default shape of `pointer`, for the enter with this serial.
    [[nodiscard]] bool show_default(wl_pointer *pointer, std::uint32_t serial) noexcept;

    // Destroys the device made for the pointer it was asked about, so the next show asks for a new
    // one.
    void forget_pointer() noexcept;

    // Idempotent-safe: destroys what it owns and leaves the object closed.
    void close() noexcept;

  private:
    wp_cursor_shape_manager_v1 *m_manager = nullptr;
    wp_cursor_shape_device_v1 *m_device = nullptr;
    wl_pointer *m_device_pointer = nullptr;
};

} // namespace glintfx::platform
