// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/key_repeat_schedule.hpp"

#include <algorithm>

#include "platform/input/physical_key_modifiers.hpp"

// platform/input/key_repeat_schedule.cpp - atom 10 of INPUT-SEQUENCE-CORE. Pure integer grid
// arithmetic on nanosecond ticks: no clock is read here, so the caller's now is the only time.

namespace glintfx {

namespace {

constexpr std::int64_t kNanosPerSecond = 1000000000;

bool same_key(key_slot a, key_slot b) noexcept {
    if (a.key != b.key) {
        return false;
    }
    return a.key != gltfx_physical_key::unknown || a.native_code == b.native_code;
}

} // namespace

void key_repeat_schedule::configure(std::uint32_t rate_per_s, gltfx_duration delay) noexcept {
    m_delay = std::max<std::int64_t>(0, delay.nanoseconds);
    if (rate_per_s == 0) {
        m_running = false;
        m_interval = 0;
        return;
    }
    m_interval = std::max<std::int64_t>(1, kNanosPerSecond / rate_per_s);
    if (m_running) {
        m_next_due = first_point_after(m_last_now);
    }
}

void key_repeat_schedule::key_pressed(key_slot slot, gltfx_time_point when) noexcept {
    if (modifier_bit(slot.key).has_value()) {
        return;
    }
    m_running = m_interval != 0;
    m_key = slot;
    m_origin = when.ticks;
    m_last_now = when.ticks;
    m_next_due = m_origin + m_delay;
}

void key_repeat_schedule::key_released(key_slot slot) noexcept {
    if (m_running && same_key(slot, m_key)) {
        m_running = false;
    }
}

std::optional<key_slot> key_repeat_schedule::due(gltfx_time_point now) noexcept {
    m_last_now = now.ticks;
    if (!m_running || now.ticks < m_next_due) {
        return std::nullopt;
    }
    m_next_due = first_point_after(now.ticks);
    return m_key;
}

// The first grid point strictly after now; a point at or before now is never answered.
std::int64_t key_repeat_schedule::first_point_after(std::int64_t now) const noexcept {
    const std::int64_t first = m_origin + m_delay;
    if (now < first || m_interval == 0) {
        return first;
    }
    return first + ((now - first) / m_interval + 1) * m_interval;
}

} // namespace glintfx
