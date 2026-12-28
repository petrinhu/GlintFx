// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/default_cursor.hpp"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstddef>
#include <cstdint>
#include <span>

#include <wayland-client.h>

#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/drawn_arrow.hpp"
#include "platform/wayland/global_catalog.hpp"

// platform/wayland/default_cursor.cpp - see the header. The arrow is k_arrow_side square
// ARGB8888 pixels in one buffer of one pool. The pool's memory is a memfd that stays mapped
// until close(), so the compositor can read it at any later enter. The memory and the
// protocol steps are separate functions, each short enough to read whole.

namespace glintfx::platform {

namespace {

constexpr std::uint32_t k_shm_version = 1;
constexpr std::int32_t k_bytes_per_pixel = 4;
constexpr std::size_t k_arrow_pixels =
    static_cast<std::size_t>(k_arrow_side) * static_cast<std::size_t>(k_arrow_side);
constexpr std::size_t k_arrow_bytes = k_arrow_pixels * sizeof(std::uint32_t);
constexpr std::int32_t k_arrow_stride = static_cast<std::int32_t>(k_arrow_side) * k_bytes_per_pixel;
constexpr std::int32_t k_hotspot = 0;

// A memfd of one arrow, painted. Returns its fd, or -1; on success *map is the mapping.
int painted_arrow_memfd(void **map) noexcept {
    const int fd = memfd_create("glintfx-default-cursor", MFD_CLOEXEC);
    if (fd < 0) {
        return -1;
    }
    if (::ftruncate(fd, static_cast<off_t>(k_arrow_bytes)) != 0) {
        ::close(fd);
        return -1;
    }
    void *mapping = ::mmap(nullptr, k_arrow_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mapping == MAP_FAILED) {
        ::close(fd);
        return -1;
    }
    paint_arrow(std::span<std::uint32_t>(static_cast<std::uint32_t *>(mapping), k_arrow_pixels));
    *map = mapping;
    return fd;
}

wl_shm *bind_shm(wayland_display_adapter &display) noexcept {
    const wayland_global *global = display.globals().find_by_interface("wl_shm");
    if (global == nullptr) {
        return nullptr;
    }
    gltfx_rslt<void *> bound = display.bind(*global, wl_shm_interface, k_shm_version);
    if (bound.has_error()) {
        return nullptr;
    }
    return static_cast<wl_shm *>(bound.value());
}

} // namespace

default_cursor::~default_cursor() { close(); }

void default_cursor::open(wayland_display_adapter &display, wl_compositor *compositor) noexcept {
    release_arrow(); // a second open replaces the arrow; the old one is not leaked
    m_arrow_tried = false;
    m_display = &display;
    m_compositor = compositor;
    (void)m_shape.open(display);
}

bool default_cursor::ensure_arrow() noexcept {
    if (m_surface != nullptr) {
        return true;
    }
    if (m_arrow_tried || m_display == nullptr || m_compositor == nullptr) {
        return false;
    }
    m_arrow_tried = true;
    return make_arrow(*m_display, m_compositor);
}

bool default_cursor::make_arrow(wayland_display_adapter &display,
                                wl_compositor *compositor) noexcept {
    wl_shm *shm = bind_shm(display);
    if (shm == nullptr) {
        return false;
    }
    void *map = nullptr;
    const int fd = painted_arrow_memfd(&map);
    if (fd < 0) {
        wl_proxy_destroy(reinterpret_cast<wl_proxy *>(shm));
        return false;
    }
    m_map = map;
    m_map_size = k_arrow_bytes;
    m_pool = wl_shm_create_pool(shm, fd, static_cast<std::int32_t>(k_arrow_bytes));
    ::close(fd);
    wl_proxy_destroy(reinterpret_cast<wl_proxy *>(shm)); // the pool keeps what it needs
    if (m_pool == nullptr) {
        release_arrow();
        return false;
    }
    m_buffer = wl_shm_pool_create_buffer(m_pool, 0, static_cast<std::int32_t>(k_arrow_side),
                                         static_cast<std::int32_t>(k_arrow_side), k_arrow_stride,
                                         WL_SHM_FORMAT_ARGB8888);
    m_surface = wl_compositor_create_surface(compositor);
    if (m_buffer == nullptr || m_surface == nullptr) {
        release_arrow();
        return false;
    }
    wl_surface_attach(m_surface, m_buffer, 0, 0);
    wl_surface_damage(m_surface, 0, 0, static_cast<std::int32_t>(k_arrow_side),
                      static_cast<std::int32_t>(k_arrow_side));
    wl_surface_commit(m_surface);
    return true;
}

void default_cursor::show(wl_pointer *pointer, std::uint32_t serial) noexcept {
    if (pointer == nullptr) {
        return;
    }
    if (m_shape.show_default(pointer, serial)) {
        return;
    }
    if (!ensure_arrow()) {
        return;
    }
    wl_pointer_set_cursor(pointer, serial, m_surface, k_hotspot, k_hotspot);
}

void default_cursor::forget_pointer() noexcept { m_shape.forget_pointer(); }

void default_cursor::release_arrow() noexcept {
    if (m_buffer != nullptr) {
        wl_buffer_destroy(m_buffer);
        m_buffer = nullptr;
    }
    if (m_surface != nullptr) {
        wl_surface_destroy(m_surface);
        m_surface = nullptr;
    }
    if (m_pool != nullptr) {
        wl_shm_pool_destroy(m_pool);
        m_pool = nullptr;
    }
    if (m_map != nullptr) {
        ::munmap(m_map, m_map_size);
        m_map = nullptr;
        m_map_size = 0;
    }
}

void default_cursor::close() noexcept {
    release_arrow();
    m_shape.close();
    m_display = nullptr;
    m_compositor = nullptr;
    m_arrow_tried = false;
}

} // namespace glintfx::platform
