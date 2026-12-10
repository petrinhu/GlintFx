// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/wayland/window_input.hpp"

#include <cstdint>

#include "platform/input/physical_key_modifiers.hpp"

// platform/wayland/window_input.cpp - see the header. The size ratio is computed in float from
// the two window sizes; a zero logical size gives the identity, so a window that has not been
// configured yet reports logical positions as pixel positions.

namespace glintfx::platform {

namespace {

float ratio(std::uint32_t pixels, std::uint32_t logical) noexcept {
    return logical == 0 ? 1.0F : static_cast<float>(pixels) / static_cast<float>(logical);
}

key_slot slot_of(const input_fact &fact) noexcept { return key_slot{fact.key, fact.native_code}; }

} // namespace

wayland_window_input::wayland_window_input(const window_state &state) noexcept : m_state(state) {}

gltfx_vec2_screen wayland_window_input::pixel_of(gltfx_vec2_screen logical) const noexcept {
    const window_size pixels = m_state.pixel_size();
    const window_size units = m_state.logical_size();
    return gltfx_vec2_screen{
        .x = logical.x * ratio(pixels.width, units.width),
        .y = logical.y * ratio(pixels.height, units.height),
    };
}

void wayland_window_input::feed_repeat(const input_fact &fact) noexcept {
    if (fact.kind != input_fact_kind::key_pressed) {
        return;
    }
    if (modifier_bit(fact.key).has_value()) {
        return; // the repeat schedule ignores modifiers too; this keeps the intent explicit
    }
    m_repeat.key_pressed(slot_of(fact), fact.received_at);
    m_repeating = slot_of(fact);
}

void wayland_window_input::stop_repeat() noexcept {
    if (m_repeating.has_value()) {
        m_repeat.key_released(*m_repeating);
        m_repeating.reset();
    }
}

void wayland_window_input::apply(const input_fact &fact) noexcept {
    input_fact placed = fact;
    placed.pixel_position = pixel_of(fact.logical_position);
    if (fact.kind == input_fact_kind::key_released && m_repeating.has_value() &&
        m_repeating->key == fact.key) {
        stop_repeat();
    }
    if (fact.kind == input_fact_kind::focus_lost) {
        stop_repeat();
    }
    m_step.apply(placed);
    feed_repeat(placed);
}

void wayland_window_input::configure_repeat(std::uint32_t rate_per_s,
                                            gltfx_duration delay) noexcept {
    m_repeat.configure(rate_per_s, delay);
}

void wayland_window_input::close_step(gltfx_time_point now) noexcept {
    if (const auto due = m_repeat.due(now); due.has_value()) {
        input_fact repeat{};
        repeat.kind = input_fact_kind::key_repeat_requested;
        repeat.key = due->key;
        repeat.native_code = due->native_code;
        repeat.received_at = now;
        m_step.apply(repeat);
    }
    m_step.close(now);
}

} // namespace glintfx::platform
