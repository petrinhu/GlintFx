// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/cursor_shape.hpp"

#include <cstdint>

#include <wayland-client.h>

#include "cursor-shape-v1-client-protocol.h"
#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/global_catalog.hpp"

// cursor_shape_protocol.cpp - the variant compiled when cursor-shape-v1.xml exists. The
// generated binding comes from GlintfxWaylandProtocols.cmake; nothing here is hand-written
// protocol code. Version 1 is bound: the default shape is the only request we send.

namespace glintfx::platform {

namespace {

constexpr std::uint32_t k_manager_version = 1;

} // namespace

bool cursor_shape::open(wayland_display_adapter &display) noexcept {
    if (m_manager != nullptr) {
        return true;
    }
    const wayland_global *global =
        display.globals().find_by_interface("wp_cursor_shape_manager_v1");
    if (global == nullptr) {
        return false;
    }
    gltfx_rslt<void *> bound =
        display.bind(*global, wp_cursor_shape_manager_v1_interface, k_manager_version);
    if (bound.has_error()) {
        return false;
    }
    m_manager = static_cast<wp_cursor_shape_manager_v1 *>(bound.value());
    return true;
}

bool cursor_shape::show_default(wl_pointer *pointer, std::uint32_t serial) noexcept {
    if (m_manager == nullptr || pointer == nullptr) {
        return false;
    }
    if (m_device == nullptr || m_device_pointer != pointer) {
        if (m_device != nullptr) {
            wp_cursor_shape_device_v1_destroy(m_device);
        }
        m_device = wp_cursor_shape_manager_v1_get_pointer(m_manager, pointer);
        m_device_pointer = pointer;
    }
    wp_cursor_shape_device_v1_set_shape(m_device, serial, WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_DEFAULT);
    return true;
}

void cursor_shape::forget_pointer() noexcept {
    if (m_device != nullptr) {
        wp_cursor_shape_device_v1_destroy(m_device);
        m_device = nullptr;
    }
    m_device_pointer = nullptr;
}

void cursor_shape::close() noexcept {
    if (m_device != nullptr) {
        wp_cursor_shape_device_v1_destroy(m_device);
        m_device = nullptr;
    }
    if (m_manager != nullptr) {
        wp_cursor_shape_manager_v1_destroy(m_manager);
        m_manager = nullptr;
    }
    m_device_pointer = nullptr;
}

} // namespace glintfx::platform
