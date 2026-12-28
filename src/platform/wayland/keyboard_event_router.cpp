// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/keyboard_event_router.hpp"

#include <cstdint>
#include <span>

#include <glintfx/core/time.hpp>

#include "platform/input/evdev_key_usage.hpp"
#include "platform/input/physical_key_modifiers.hpp"
#include "platform/wayland/entered_modifiers.hpp"

// platform/wayland/keyboard_event_router.cpp - see the header. A key code above 16 bits cannot
// be an evdev code and is dropped, as entered_modifiers drops it. The repeat delay arrives in
// milliseconds and leaves as a gltfx_duration in nanoseconds.

namespace glintfx::platform {

namespace {

constexpr std::uint32_t k_max_evdev_code = 0xFFFFU;
constexpr std::int64_t k_nanoseconds_per_millisecond = 1000000;

input_fact make_fact(input_fact_kind kind, std::uint8_t modifier_bits) noexcept {
    input_fact fact{};
    fact.kind = kind;
    fact.modifier_bits = modifier_bits;
    fact.received_at = gltfx_now();
    return fact;
}

} // namespace

keyboard_event_router::keyboard_event_router(const input_target_table &targets,
                                             const input_fact_sink &sink) noexcept
    : m_targets(targets), m_sink(sink) {}

void keyboard_event_router::deliver(const input_fact &fact) noexcept {
    if (m_window.has_value() && m_sink.deliver != nullptr) {
        m_sink.deliver(m_sink.context, *m_window, fact);
    }
}

void keyboard_event_router::enter(std::uintptr_t surface,
                                  std::span<const std::uint32_t> keys) noexcept {
    m_window = m_targets.target_of(surface);
    m_modifier_bits = entered_modifier_bits(keys);
    deliver(make_fact(input_fact_kind::focus_gained, m_modifier_bits));
}

void keyboard_event_router::leave() noexcept {
    deliver(make_fact(input_fact_kind::focus_lost, m_modifier_bits));
    m_window.reset();
    m_modifier_bits = 0;
}

void keyboard_event_router::key(std::uint32_t evdev_code, bool pressed) noexcept {
    if (!m_window.has_value()) {
        return;
    }
    // A code above 16 bits has no physical key: it arrives as unknown, with its whole code (I11).
    const bool in_range = evdev_code <= k_max_evdev_code;
    const gltfx_physical_key physical =
        in_range ? evdev_key_to_physical(static_cast<std::uint16_t>(evdev_code))
                 : gltfx_physical_key::unknown;
    if (in_range) {
        if (const auto bit = modifier_bit(physical); bit.has_value()) {
            // Unsigned arithmetic only: the mask is a plain bit set and clearing it is a bitwise
            // and.
            const auto mask = static_cast<unsigned int>(*bit);
            const auto bits = static_cast<unsigned int>(m_modifier_bits);
            const unsigned int next = pressed ? (bits | mask) : (bits & ~mask);
            m_modifier_bits = static_cast<std::uint8_t>(next);
        }
    }
    input_fact fact = make_fact(
        pressed ? input_fact_kind::key_pressed : input_fact_kind::key_released, m_modifier_bits);
    fact.key = physical;
    fact.native_code = evdev_code;
    deliver(fact);
}

void keyboard_event_router::repeat_info(std::int32_t rate_per_s, std::int32_t delay_ms) noexcept {
    if (m_sink.repeat_changed == nullptr) {
        return;
    }
    const auto rate = rate_per_s < 0 ? std::uint32_t{0} : static_cast<std::uint32_t>(rate_per_s);
    const auto delay_ns =
        static_cast<std::int64_t>(delay_ms < 0 ? 0 : delay_ms) * k_nanoseconds_per_millisecond;
    m_sink.repeat_changed(m_sink.context, rate, gltfx_duration{delay_ns});
}

void keyboard_event_router::forget_window(std::uint32_t window) noexcept {
    if (m_window == window) {
        m_window.reset();
        m_modifier_bits = 0;
    }
}

void keyboard_event_router::close() noexcept {
    if (m_window.has_value()) {
        leave();
    }
}

} // namespace glintfx::platform
