// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/input/input_step.hpp"

#include <array>
#include <cstddef>

#include "platform/input/focus_transition.hpp"
#include "platform/input/physical_key_modifiers.hpp"

// platform/input/input_step.cpp - atom 12 of INPUT-SEQUENCE-CORE. Counts are per known key only;
// unknown keys still change the held state and still get their events, but are not counted.

namespace glintfx {

namespace {

constexpr std::size_t kKeyCount = 256;

bool is_counted_key(gltfx_physical_key key) noexcept {
    return key != gltfx_physical_key::unknown && static_cast<std::size_t>(key) < kKeyCount;
}

std::size_t key_index(gltfx_physical_key key) noexcept { return static_cast<std::size_t>(key); }

key_slot slot_of(const input_fact &fact) noexcept { return key_slot{fact.key, fact.native_code}; }

gltfx_input_event_kind event_kind_of(input_fact_kind kind) noexcept {
    switch (kind) {
    case input_fact_kind::key_pressed:
        return gltfx_input_event_kind::key_pressed;
    case input_fact_kind::key_released:
        return gltfx_input_event_kind::key_released;
    case input_fact_kind::key_repeat_requested:
        return gltfx_input_event_kind::key_repeated;
    case input_fact_kind::focus_gained:
        return gltfx_input_event_kind::focus_gained;
    case input_fact_kind::focus_lost:
        return gltfx_input_event_kind::focus_lost;
    case input_fact_kind::mouse_entered:
        return gltfx_input_event_kind::mouse_entered;
    case input_fact_kind::mouse_left:
        return gltfx_input_event_kind::mouse_left;
    case input_fact_kind::mouse_moved:
        return gltfx_input_event_kind::mouse_moved;
    case input_fact_kind::mouse_button_pressed:
        return gltfx_input_event_kind::mouse_button_pressed;
    case input_fact_kind::mouse_button_released:
        return gltfx_input_event_kind::mouse_button_released;
    case input_fact_kind::wheel_scrolled:
        return gltfx_input_event_kind::wheel_scrolled;
    case input_fact_kind::mouse_capture_lost:
        return gltfx_input_event_kind::unknown;
    }
    return gltfx_input_event_kind::unknown;
}

} // namespace

void input_step::apply(const input_fact &fact) noexcept {
    switch (fact.kind) {
    case input_fact_kind::key_pressed:
        apply_key_pressed(fact);
        break;
    case input_fact_kind::key_released:
        apply_key_released(fact);
        break;
    case input_fact_kind::key_repeat_requested:
        apply_repeat(fact);
        break;
    case input_fact_kind::focus_gained:
        gain_focus(m_held, fact.modifier_bits);
        break;
    case input_fact_kind::focus_lost:
        count_cancels(fact.received_at);
        break;
    case input_fact_kind::mouse_entered:
    case input_fact_kind::mouse_left:
    case input_fact_kind::mouse_moved:
        m_mouse_pixel = fact.pixel_position;
        m_mouse_logical = fact.logical_position;
        break;
    default:
        break;
    }
}

void input_step::close(gltfx_time_point) noexcept {
    m_closed = m_current;
    m_current = step_counts{};
}

event_draft input_step::stamp(const input_fact &fact) const noexcept {
    event_draft draft{};
    draft.received_at = fact.received_at;
    draft.kind = event_kind_of(fact.kind);
    draft.physical_key = fact.key;
    draft.mouse_button = fact.button;
    draft.held_modifier_keys = m_held.modifier_bits();
    draft.canceled = fact.canceled;
    draft.native_code = fact.native_code;
    draft.mouse_pixel_position = m_mouse_pixel;
    draft.mouse_logical_position = m_mouse_logical;
    draft.wheel_notches = fact.wheel_notches;
    return draft;
}

std::uint32_t input_step::key_presses(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_closed.presses[key_index(key)] : 0;
}

std::uint32_t input_step::key_releases(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_closed.releases[key_index(key)] : 0;
}

std::uint32_t input_step::key_canceled_releases(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_closed.canceled[key_index(key)] : 0;
}

std::uint32_t input_step::key_repeats(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_closed.repeats[key_index(key)] : 0;
}

bool input_step::key_is_down(gltfx_physical_key key) const noexcept {
    return m_held.is_down(key_slot{key, 0});
}

gltfx_vec2_screen input_step::mouse_pixel_position() const noexcept { return m_mouse_pixel; }

void input_step::apply_key_pressed(const input_fact &fact) noexcept {
    if (!m_held.press(slot_of(fact)) || !is_counted_key(fact.key)) {
        return;
    }
    ++m_current.presses[key_index(fact.key)];
}

void input_step::apply_key_released(const input_fact &fact) noexcept {
    if (!m_held.release(slot_of(fact)) || !is_counted_key(fact.key)) {
        return;
    }
    ++m_current.releases[key_index(fact.key)];
}

// A repeat counts only for a known, non-modifier key that is down, and only once per step.
void input_step::apply_repeat(const input_fact &fact) noexcept {
    if (modifier_bit(fact.key).has_value() || !is_counted_key(fact.key)) {
        return;
    }
    if (!m_held.is_down(slot_of(fact)) || m_current.repeats[key_index(fact.key)] != 0) {
        return;
    }
    ++m_current.repeats[key_index(fact.key)];
}

// Cancels every held key and button: the user did not let go. Each canceled key release counts
// in releases and in canceled. Button cancels are applied to the held state only, for now.
void input_step::count_cancels(gltfx_time_point when) noexcept {
    std::array<input_fact, 16> buffer{};
    std::size_t written = 0;
    do {
        written = cancel_keys(m_held, when, buffer);
        for (std::size_t i = 0; i < written; ++i) {
            count_canceled_key(buffer[i]);
        }
    } while (written == buffer.size());
    do {
        written = cancel_buttons(m_held, when, buffer);
    } while (written == buffer.size());
}

void input_step::count_canceled_key(const input_fact &fact) noexcept {
    if (!is_counted_key(fact.key)) {
        return;
    }
    ++m_current.releases[key_index(fact.key)];
    ++m_current.canceled[key_index(fact.key)];
}

} // namespace glintfx
