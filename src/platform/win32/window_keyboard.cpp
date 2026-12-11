// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/win32/window_keyboard.hpp"

#if defined(_WIN32)

#include <array>

#include "platform/win32/modifier_virtual_key.hpp"
#include "platform/win32/window_message.hpp"

namespace glintfx::platform {

namespace {

bool is_system_key(UINT msg) noexcept { return msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP; }

bool is_key_message(UINT msg) noexcept {
    return msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP;
}

} // namespace

window_keyboard::window_keyboard(input_step &step, const keyboard_sources &sources) noexcept
    : m_step(step), m_sources(sources) {}

bool window_keyboard::handle(const win32_window_message &message, gltfx_time_point now) noexcept {
    switch (message.msg) {
    case WM_SETFOCUS: {
        input_fact fact{};
        fact.kind = input_fact_kind::focus_gained;
        fact.received_at = now;
        fact.modifier_bits = held_modifier_bits(m_sources.keys);
        m_step.apply(fact);
        m_noted.read(m_sources.keys);
        m_missed.inherit_modifiers(fact.modifier_bits);
        return true;
    }
    case WM_KILLFOCUS: {
        input_fact fact{};
        fact.kind = input_fact_kind::focus_lost;
        fact.received_at = now;
        m_step.apply(fact);
        m_noted.clear();
        m_missed.clear();
        return true;
    }
    case WM_EXITSIZEMOVE:
        // A release sent during the move can come late: every key is checked here (I14).
        deliver_recovered(missed_key_scope::every_key, now);
        return true;
    case WM_EXITMENULOOP:
        // The system menu closed: a release sent while it was open is checked now, as the size loop
        // end does (I14).
        deliver_recovered(missed_key_scope::every_key, now);
        return true;
    case WM_ENTERSIZEMOVE:
        return true;
    case WM_SYSCOMMAND:
        return swallows_the_menu_command(message);
    default:
        break;
    }
    if (is_key_message(message.msg)) {
        return handle_key(message, now);
    }
    return false;
}

bool window_keyboard::handle_key(const win32_window_message &message,
                                 gltfx_time_point now) noexcept {
    const bool consumed = !is_system_key(message.msg);
    const key_message key = read_key_message(message, m_sources.map);
    const key_slot slot{key.key, key.native_code};

    if (m_noted.swallows(key)) {
        return consumed;
    }
    if (key.released) {
        if (tells_only_the_release(key.key) && !m_missed.is_held(slot)) {
            deliver(input_fact_kind::key_pressed, slot, now);
            m_missed.key_pressed(slot, key.virtual_key);
        }
        if (!m_missed.is_held(slot)) {
            // A release with no delivered press (the fake Control of AltGr, for one) is no fact.
            return consumed;
        }
        deliver(input_fact_kind::key_released, slot, now);
        m_missed.key_released(slot);
        return consumed;
    }

    MSG next{};
    const bool has_next =
        m_sources.next_key_message != nullptr && m_sources.next_key_message(message.hwnd, next);
    const LONG time = m_sources.message_time != nullptr ? m_sources.message_time() : 0;
    if (is_alt_gr_control(message, time, has_next ? &next : nullptr)) {
        return consumed;
    }
    if (key.repeated) {
        deliver(input_fact_kind::key_repeat_requested, slot, now);
    } else {
        deliver(input_fact_kind::key_pressed, slot, now);
        m_missed.key_pressed(slot, key.virtual_key);
    }
    return consumed;
}

void window_keyboard::before_step_close(gltfx_time_point now) noexcept {
    deliver_recovered(missed_key_scope::silent_keys, now);
    m_noted.forget_released(m_sources.keys);
}

void window_keyboard::deliver(input_fact_kind kind, key_slot slot, gltfx_time_point now) noexcept {
    input_fact fact{};
    fact.kind = kind;
    fact.key = slot.key;
    fact.native_code = slot.native_code;
    fact.received_at = now;
    fact.canceled = false;
    m_step.apply(fact);
}

void window_keyboard::deliver_recovered(missed_key_scope scope, gltfx_time_point now) noexcept {
    std::array<key_slot, 32> recovered{};
    const std::size_t count = m_missed.take(m_sources.keys, scope, recovered);
    for (std::size_t index = 0; index < count; ++index) {
        deliver(input_fact_kind::key_released, recovered[index], now);
    }
    if (scope == missed_key_scope::every_key) {
        m_noted.forget_released(m_sources.keys);
    }
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
