// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/pointer_adapter.hpp"

#include <cstdint>

#include <wayland-client.h>

// platform/wayland/pointer_adapter.cpp - see the header. Each handler is a C callback from
// libwayland, so it is noexcept (GL-22) and forwards to the router, which has no protocol
// type. wl_fixed_t is a 24.8 int32, read as such. A version-5 pointer sends frame; below it,
// after_event() flushes the router after every event instead.

namespace glintfx::platform {

namespace {

constexpr std::uint32_t k_frame_version = 5;
constexpr std::uint32_t k_release_version = 3;

std::uintptr_t key_of(const wl_surface *surface) noexcept {
    return reinterpret_cast<std::uintptr_t>(surface);
}

} // namespace

pointer_adapter::pointer_adapter(const input_target_table &targets, const input_fact_sink &sink,
                                 default_cursor &cursor) noexcept
    : m_router(targets, sink), m_cursor(cursor) {}

pointer_adapter::~pointer_adapter() { close(); }

void pointer_adapter::open(wl_seat *seat) noexcept {
    if (m_pointer != nullptr || seat == nullptr) {
        return;
    }
    m_pointer = wl_seat_get_pointer(seat);
    if (m_pointer == nullptr) {
        return;
    }
    m_version = wl_proxy_get_version(reinterpret_cast<wl_proxy *>(m_pointer));
    (void)wl_pointer_add_listener(m_pointer, &listener(), this);
}

void pointer_adapter::close() noexcept {
    if (m_pointer == nullptr) {
        return;
    }
    m_router.close();
    m_cursor.forget_pointer(); // before the pointer goes: its address may come back
    if (m_version >= k_release_version) {
        wl_pointer_release(m_pointer);
    } else {
        wl_proxy_destroy(reinterpret_cast<wl_proxy *>(m_pointer));
    }
    m_pointer = nullptr;
    m_version = 0;
}

void pointer_adapter::after_event() noexcept {
    if (m_version < k_frame_version) {
        m_router.frame();
    }
}

void pointer_adapter::on_enter(void *data, wl_pointer *pointer, std::uint32_t serial,
                               wl_surface *surface, std::int32_t x, std::int32_t y) noexcept {
    auto *self = static_cast<pointer_adapter *>(data);
    self->m_cursor.show(pointer, serial);
    self->m_router.enter(key_of(surface), x, y);
    self->after_event();
}

void pointer_adapter::on_leave(void *data, wl_pointer * /*pointer*/, std::uint32_t /*serial*/,
                               wl_surface * /*surface*/) noexcept {
    auto *self = static_cast<pointer_adapter *>(data);
    self->m_router.leave();
    self->after_event();
}

void pointer_adapter::on_motion(void *data, wl_pointer * /*pointer*/, std::uint32_t /*time*/,
                                std::int32_t x, std::int32_t y) noexcept {
    auto *self = static_cast<pointer_adapter *>(data);
    self->m_router.motion(x, y);
    self->after_event();
}

void pointer_adapter::on_button(void *data, wl_pointer * /*pointer*/, std::uint32_t /*serial*/,
                                std::uint32_t /*time*/, std::uint32_t button,
                                std::uint32_t state) noexcept {
    auto *self = static_cast<pointer_adapter *>(data);
    self->m_router.button(button, state == WL_POINTER_BUTTON_STATE_PRESSED);
    self->after_event();
}

void pointer_adapter::on_axis(void *data, wl_pointer * /*pointer*/, std::uint32_t /*time*/,
                              std::uint32_t axis, std::int32_t value) noexcept {
    auto *self = static_cast<pointer_adapter *>(data);
    self->m_router.axis(axis, value);
    self->after_event();
}

void pointer_adapter::on_frame(void *data, wl_pointer * /*pointer*/) noexcept {
    static_cast<pointer_adapter *>(data)->m_router.frame();
}

void pointer_adapter::on_axis_source(void * /*data*/, wl_pointer * /*pointer*/,
                                     std::uint32_t /*source*/) noexcept {}

void pointer_adapter::on_axis_stop(void * /*data*/, wl_pointer * /*pointer*/,
                                   std::uint32_t /*time*/, std::uint32_t /*axis*/) noexcept {}

void pointer_adapter::on_axis_discrete(void *data, wl_pointer * /*pointer*/, std::uint32_t axis,
                                       std::int32_t steps) noexcept {
    auto *self = static_cast<pointer_adapter *>(data);
    self->m_router.axis_discrete(axis, steps);
    self->after_event();
}

void pointer_adapter::on_axis_value120(void *data, wl_pointer * /*pointer*/, std::uint32_t axis,
                                       std::int32_t value120) noexcept {
    auto *self = static_cast<pointer_adapter *>(data);
    self->m_router.axis_value120(axis, value120);
    self->after_event();
}

const wl_pointer_listener &pointer_adapter::listener() noexcept {
    static const wl_pointer_listener table{
        .enter = &on_enter,
        .leave = &on_leave,
        .motion = &on_motion,
        .button = &on_button,
        .axis = &on_axis,
        .frame = &on_frame,
        .axis_source = &on_axis_source,
        .axis_stop = &on_axis_stop,
        .axis_discrete = &on_axis_discrete,
        .axis_value120 = &on_axis_value120,
#ifdef WL_POINTER_AXIS_RELATIVE_DIRECTION_SINCE_VERSION
        // Version 9 and later: the header on this machine has it, so it is named and left out.
        .axis_relative_direction = nullptr,
#endif
#ifdef WL_POINTER_WARP_SINCE_VERSION
        .warp = nullptr,
#endif
    };
    return table;
}

} // namespace glintfx::platform
