// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/wayland/default_cursor.hpp"

#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <sys/types.h>

#include <cstddef>
#include <cstdint>
#include <span>

#include <wayland-client.h>

#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/drawn_arrow.hpp"
#include "platform/wayland/global_catalog.hpp"

// platform/wayland/default_cursor.cpp - see the header. The arrow is k_arrow_side square
// ARGB8888 pixels, a stride of four bytes per pixel, one buffer in one pool, and the pool's
// memory is a memfd that stays mapped until close(), so the compositor can read it at any
// later enter.

namespace glintfx::platform {

namespace {

constexpr std::uint32_t k_shm_version = 1;
constexpr std::int32_t k_bytes_per_pixel = 4;
constexpr std::size_t k_arrow_pixels =
    static_cast<std::size_t>(k_arrow_side) * static_cast<std::size_t>(k_arrow_side);
constexpr std::size_t k_arrow_bytes = k_arrow_pixels * sizeof(std::uint32_t);
constexpr std::int32_t k_arrow_stride = static_cast<std::int32_t>(k_arrow_side) * k_bytes_per_pixel;
constexpr std::int32_t k_hotspot = 0;

} // namespace

default_cursor::~default_cursor() { close(); }

void default_cursor::open(wayland_display_adapter &display, wl_compositor *compositor) noexcept {
    (void)m_shape.open(display);
    if (compositor != nullptr) {
        (void)make_arrow(display, compositor);
    }
}

bool default_cursor::make_arrow(wayland_display_adapter &display,
                                wl_compositor *compositor) noexcept {
    const wayland_global *shm_global = display.globals().find_by_interface("wl_shm");
    if (shm_global == nullptr) {
        return false;
    }
    gltfx_rslt<void *> shm_bound = display.bind(*shm_global, wl_shm_interface, k_shm_version);
    if (shm_bound.has_error()) {
        return false;
    }
    auto *shm = static_cast<wl_shm *>(shm_bound.value());

    const int fd = memfd_create("glintfx-default-cursor", MFD_CLOEXEC);
    if (fd < 0) {
        wl_proxy_destroy(reinterpret_cast<wl_proxy *>(shm));
        return false;
    }
    void *map = nullptr;
    if (::ftruncate(fd, static_cast<off_t>(k_arrow_bytes)) == 0) {
        map = ::mmap(nullptr, k_arrow_bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    }
    if (map == MAP_FAILED || map == nullptr) {
        ::close(fd);
        wl_proxy_destroy(reinterpret_cast<wl_proxy *>(shm));
        return false;
    }
    paint_arrow(std::span<std::uint32_t>(static_cast<std::uint32_t *>(map), k_arrow_pixels));

    m_map = map;
    m_map_size = k_arrow_bytes;
    m_pool = wl_shm_create_pool(shm, fd, static_cast<std::int32_t>(k_arrow_bytes));
    ::close(fd);
    wl_proxy_destroy(reinterpret_cast<wl_proxy *>(
        shm)); // the pool keeps what it needs; the global is not used again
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
    if (m_surface != nullptr) {
        wl_pointer_set_cursor(pointer, serial, m_surface, k_hotspot, k_hotspot);
    }
}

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
}

} // namespace glintfx::platform
