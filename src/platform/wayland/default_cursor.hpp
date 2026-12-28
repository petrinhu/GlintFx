// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>

#include "platform/wayland/cursor_shape.hpp"

// platform/wayland/default_cursor.hpp - WL-POINTER atom 10 (ordem-wl-entrada.md section 2.2,
// rules 10 and 12). Shows the arrow on every pointer enter, with the enter's own serial:
// first the compositor's default shape through cursor-shape-v1; when that is not available,
// our own arrow, drawn by drawn_arrow.hpp into a memfd shared with the compositor through
// wl_shm. With neither, show() does nothing and the window goes on without a cursor.
// libwayland-cursor is not used (rule 12).

struct wl_compositor;
struct wl_pointer;
struct wl_shm;
struct wl_shm_pool;
struct wl_buffer;
struct wl_surface;

namespace glintfx::platform {

class wayland_display_adapter;

class default_cursor {
  public:
    default_cursor() noexcept = default;
    ~default_cursor();

    // Pinned: the shape device and the surface refer to this object's own state.
    default_cursor(const default_cursor &) = delete;
    default_cursor &operator=(const default_cursor &) = delete;
    default_cursor(default_cursor &&) = delete;
    default_cursor &operator=(default_cursor &&) = delete;

    // Takes what the compositor offers: cursor-shape, and wl_shm for our own arrow. Either,
    // both or neither may be there; a missing one is not an error. Opening draws and commits
    // nothing: our own arrow is made on the first show that cursor-shape does not serve. The
    // display and the compositor must outlive this object until close().
    void open(wayland_display_adapter &display, wl_compositor *compositor) noexcept;

    // Called on every enter of `pointer`, with that enter's serial. cursor-shape serves it when
    // it is open; otherwise our arrow is made now, once, and set for this enter.
    void show(wl_pointer *pointer, std::uint32_t serial) noexcept;

    // Forgets the device made for `pointer`. Call it before the wl_pointer is released: the
    // compositor may later hand a new pointer the same address, and the old device is inert.
    void forget_pointer() noexcept;

    // Destroys what open() made, in reverse order. Safe to call more than once.
    void close() noexcept;

  private:
    [[nodiscard]] bool make_arrow(wayland_display_adapter &display,
                                  wl_compositor *compositor) noexcept;
    // True when our arrow exists. Tries to make it at most once per open(): a refusal is not
    // retried on every enter.
    [[nodiscard]] bool ensure_arrow() noexcept;
    void release_arrow() noexcept;

    wayland_display_adapter *m_display = nullptr;
    wl_compositor *m_compositor = nullptr;
    bool m_arrow_tried = false;
    cursor_shape m_shape;
    wl_surface *m_surface = nullptr;
    wl_buffer *m_buffer = nullptr;
    wl_shm_pool *m_pool = nullptr;
    void *m_map = nullptr;
    std::size_t m_map_size = 0;
};

} // namespace glintfx::platform
