// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/keyboard_adapter.hpp"

#include <unistd.h>

#include <cstdint>
#include <span>

#include <wayland-client.h>

// platform/wayland/keyboard_adapter.cpp - see the header. Each handler is a C callback from
// libwayland, so it is noexcept (GL-22). The enter list is a wl_array of 32-bit evdev codes;
// its byte size is a multiple of four, and a short array gives the codes it has.

namespace glintfx::platform {

namespace {

constexpr std::uint32_t k_release_version = 3;

std::uintptr_t key_of(const wl_surface *surface) noexcept {
    return reinterpret_cast<std::uintptr_t>(surface);
}

} // namespace

keyboard_adapter::keyboard_adapter(const input_target_table &targets,
                                   const input_fact_sink &sink) noexcept
    : m_router(targets, sink) {}

keyboard_adapter::~keyboard_adapter() { close(); }

void keyboard_adapter::open(wl_seat *seat) noexcept {
    if (m_keyboard != nullptr || seat == nullptr) {
        return;
    }
    m_keyboard = wl_seat_get_keyboard(seat);
    if (m_keyboard == nullptr) {
        return;
    }
    m_version = wl_proxy_get_version(reinterpret_cast<wl_proxy *>(m_keyboard));
    (void)wl_keyboard_add_listener(m_keyboard, &listener(), this);
}

void keyboard_adapter::close() noexcept {
    if (m_keyboard == nullptr) {
        return;
    }
    m_router.close();
    if (m_version >= k_release_version) {
        wl_keyboard_release(m_keyboard);
    } else {
        wl_proxy_destroy(reinterpret_cast<wl_proxy *>(m_keyboard));
    }
    m_keyboard = nullptr;
    m_version = 0;
}

void keyboard_adapter::on_keymap(void * /*data*/, wl_keyboard * /*keyboard*/,
                                 std::uint32_t /*format*/, int fd,
                                 std::uint32_t /*size*/) noexcept {
    ::close(fd); // rule 4: the keymap is not read; the descriptor is closed at once
}

void keyboard_adapter::on_enter(void *data, wl_keyboard * /*keyboard*/, std::uint32_t /*serial*/,
                                wl_surface *surface, wl_array *keys) noexcept {
    auto *self = static_cast<keyboard_adapter *>(data);
    std::span<const std::uint32_t> codes{};
    if (keys != nullptr && keys->data != nullptr) {
        codes = {static_cast<const std::uint32_t *>(keys->data),
                 keys->size / sizeof(std::uint32_t)};
    }
    self->m_router.enter(key_of(surface), codes);
}

void keyboard_adapter::on_leave(void *data, wl_keyboard * /*keyboard*/, std::uint32_t /*serial*/,
                                wl_surface * /*surface*/) noexcept {
    static_cast<keyboard_adapter *>(data)->m_router.leave();
}

void keyboard_adapter::on_key(void *data, wl_keyboard * /*keyboard*/, std::uint32_t /*serial*/,
                              std::uint32_t /*time*/, std::uint32_t key,
                              std::uint32_t state) noexcept {
    static_cast<keyboard_adapter *>(data)->m_router.key(key,
                                                        state == WL_KEYBOARD_KEY_STATE_PRESSED);
}

void keyboard_adapter::on_modifiers(void * /*data*/, wl_keyboard * /*keyboard*/,
                                    std::uint32_t /*serial*/, std::uint32_t /*depressed*/,
                                    std::uint32_t /*latched*/, std::uint32_t /*locked*/,
                                    std::uint32_t /*group*/) noexcept {
    // Rule 4: the modifiers of the window come from the enter's list, not from this event.
}

void keyboard_adapter::on_repeat_info(void *data, wl_keyboard * /*keyboard*/, std::int32_t rate,
                                      std::int32_t delay) noexcept {
    static_cast<keyboard_adapter *>(data)->m_router.repeat_info(rate, delay);
}

const wl_keyboard_listener &keyboard_adapter::listener() noexcept {
    static const wl_keyboard_listener table{
        .keymap = &on_keymap,
        .enter = &on_enter,
        .leave = &on_leave,
        .key = &on_key,
        .modifiers = &on_modifiers,
        .repeat_info = &on_repeat_info,
    };
    return table;
}

} // namespace glintfx::platform
