// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/input_step.hpp"

#include <array>
#include <cstddef>
#include <optional>

#include "platform/input/focus_transition.hpp"
#include "platform/input/physical_key_modifiers.hpp"

// platform/input/input_step.cpp - atom 12 of INPUT-SEQUENCE-CORE, section 6.3. Unknown keys and
// buttons whose native code is 1024 or more are listed every time and never tracked (I11).

namespace glintfx {

namespace {

constexpr std::uint32_t kTrackedNativeLimit = 1024;
constexpr std::uint32_t kKeyCountLimit = 256;
constexpr std::uint32_t kButtonCountLimit = 33;

bool allow_all(void *, std::size_t) noexcept { return true; }

bool is_counted_key(gltfx_physical_key key) noexcept {
    return key != gltfx_physical_key::unknown && static_cast<std::uint32_t>(key) < kKeyCountLimit;
}

bool is_counted_button(gltfx_mouse_button button) noexcept {
    return button != gltfx_mouse_button::none &&
           static_cast<std::uint32_t>(button) < kButtonCountLimit;
}

// The fields each kind lists (input_event.hpp); an event keeps only those, the rest stay zero.
bool kind_lists_key(input_fact_kind kind) noexcept {
    return kind == input_fact_kind::key_pressed || kind == input_fact_kind::key_released ||
           kind == input_fact_kind::key_repeat_requested;
}

bool kind_lists_button(input_fact_kind kind) noexcept {
    return kind == input_fact_kind::mouse_button_pressed ||
           kind == input_fact_kind::mouse_button_released;
}

bool kind_lists_wheel(input_fact_kind kind) noexcept {
    return kind == input_fact_kind::wheel_scrolled;
}

// Only a release can be canceled; a canceled flag on any other kind is not listed.
bool kind_is_release(input_fact_kind kind) noexcept {
    return kind == input_fact_kind::key_released || kind == input_fact_kind::mouse_button_released;
}

bool is_tracked_key(const input_fact &fact) noexcept {
    return fact.key != gltfx_physical_key::unknown || fact.native_code < kTrackedNativeLimit;
}

bool is_tracked_button(const input_fact &fact) noexcept {
    return fact.button != gltfx_mouse_button::none || fact.native_code < kTrackedNativeLimit;
}

key_slot key_slot_of(const input_fact &fact) noexcept {
    return key_slot{fact.key, fact.native_code};
}

button_slot button_slot_of(const input_fact &fact) noexcept {
    return button_slot{fact.button, fact.native_code};
}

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
        return gltfx_input_event_kind::mouse_exited;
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

input_step::input_step() noexcept : m_events(&allow_all, nullptr) {}

input_step::input_step(input_event_sequence::reserve_probe probe, void *context) noexcept
    : m_events(probe, context) {}

// A move is only remembered (coalesced); every other fact first releases the pending move, stamped
// with the state from before it, and only then changes the state.
void input_step::apply(const input_fact &fact) noexcept {
    if (fact.kind == input_fact_kind::mouse_moved) {
        m_mouse_pixel = fact.pixel_position;
        m_mouse_logical = fact.logical_position;
        static_cast<void>(m_motion.absorb(fact));
        return;
    }
    flush_motion();
    apply_non_motion(fact);
}

void input_step::close(gltfx_time_point now) noexcept {
    flush_motion();
    m_events.close_step(now);
    m_published = m_current;
    m_current = step_counts{};
    m_published_held = m_held;
    m_published_pixel = m_mouse_pixel;
    m_published_focused = m_focused;
    m_published_inside = m_inside;
    m_published_modifiers = m_held.modifier_bits();
    m_published_logical = m_mouse_logical;
    m_published_wheel = m_wheel_current;
    m_wheel_current = gltfx_vec2_screen{};
    m_repeated = held_inputs{};
}

std::span<const gltfx_input_event> input_step::events() const noexcept { return m_events.events(); }

bool input_step::is_held_now(key_slot slot) const noexcept { return m_held.is_down(slot); }

std::uint32_t input_step::key_presses(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_published.key_presses[static_cast<std::size_t>(key)] : 0;
}

std::uint32_t input_step::key_releases(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_published.key_releases[static_cast<std::size_t>(key)] : 0;
}

std::uint32_t input_step::key_canceled_releases(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_published.key_canceled[static_cast<std::size_t>(key)] : 0;
}

std::uint32_t input_step::key_repeats(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) ? m_published.key_repeats[static_cast<std::size_t>(key)] : 0;
}

bool input_step::key_is_down(gltfx_physical_key key) const noexcept {
    return is_counted_key(key) && m_published_held.is_down(key_slot{key, 0});
}

std::uint32_t input_step::button_presses(gltfx_mouse_button button) const noexcept {
    return is_counted_button(button) ? m_published.button_presses[static_cast<std::size_t>(button)]
                                     : 0;
}

std::uint32_t input_step::button_releases(gltfx_mouse_button button) const noexcept {
    return is_counted_button(button) ? m_published.button_releases[static_cast<std::size_t>(button)]
                                     : 0;
}

std::uint32_t input_step::button_canceled_releases(gltfx_mouse_button button) const noexcept {
    return is_counted_button(button) ? m_published.button_canceled[static_cast<std::size_t>(button)]
                                     : 0;
}

bool input_step::button_is_down(gltfx_mouse_button button) const noexcept {
    return is_counted_button(button) && m_published_held.is_down(button_slot{button, 0});
}

gltfx_vec2_screen input_step::mouse_pixel_position() const noexcept { return m_published_pixel; }

bool input_step::has_focus() const noexcept { return m_published_focused; }

std::uint8_t input_step::held_modifiers() const noexcept { return m_published_modifiers; }

bool input_step::mouse_is_inside_window() const noexcept { return m_published_inside; }

gltfx_vec2_screen input_step::mouse_logical_position() const noexcept {
    return m_published_logical;
}

gltfx_vec2_screen input_step::wheel_notches_this_step() const noexcept { return m_published_wheel; }

void input_step::flush_motion() noexcept {
    const std::optional<input_fact> pending = m_motion.take_pending();
    if (pending.has_value()) {
        list(*pending);
    }
}

void input_step::list(const input_fact &fact) noexcept { m_events.append(stamp(fact)); }

// The mouse position and the modifiers are the live ones: the event shows the state after it.
event_draft input_step::stamp(const input_fact &fact) const noexcept {
    event_draft draft{};
    draft.received_at = fact.received_at;
    draft.kind = event_kind_of(fact.kind);
    draft.physical_key = kind_lists_key(fact.kind) ? fact.key : gltfx_physical_key::unknown;
    draft.mouse_button = kind_lists_button(fact.kind) ? fact.button : gltfx_mouse_button::none;
    // A canceled release keeps the bits the fact carries: the state at its own moment in the batch,
    // not the state at the end of the step.
    const bool canceled = kind_is_release(fact.kind) && fact.canceled;
    draft.held_modifier_keys = canceled ? fact.modifier_bits : m_held.modifier_bits();
    draft.canceled = canceled;
    draft.native_code =
        (kind_lists_key(fact.kind) || kind_lists_button(fact.kind)) ? fact.native_code : 0;
    draft.mouse_pixel_position = m_mouse_pixel;
    draft.mouse_logical_position = m_mouse_logical;
    draft.wheel_notches = kind_lists_wheel(fact.kind) ? fact.wheel_notches : gltfx_vec2_screen{};
    return draft;
}

void input_step::apply_non_motion(const input_fact &fact) noexcept {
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
    case input_fact_kind::mouse_button_pressed:
        apply_button(fact, true);
        break;
    case input_fact_kind::mouse_button_released:
        apply_button(fact, false);
        break;
    default:
        apply_window_fact(fact);
        break;
    }
}

// Focus and pointer facts: they change the window's state, never a key or a button directly.
void input_step::apply_window_fact(const input_fact &fact) noexcept {
    switch (fact.kind) {
    case input_fact_kind::focus_gained:
        m_focused = true;
        gain_focus(m_held, fact.modifier_bits);
        list(fact);
        break;
    case input_fact_kind::focus_lost:
        apply_focus_lost(fact);
        break;
    case input_fact_kind::mouse_entered:
        m_inside = true;
        m_mouse_pixel = fact.pixel_position;
        m_mouse_logical = fact.logical_position;
        list(fact);
        break;
    case input_fact_kind::mouse_left:
        m_inside = false;
        release_held_buttons(fact.received_at);
        list(fact);
        break;
    case input_fact_kind::wheel_scrolled:
        m_wheel_current.x += fact.wheel_notches.x;
        m_wheel_current.y += fact.wheel_notches.y;
        list(fact);
        break;
    case input_fact_kind::mouse_capture_lost:
        release_held_buttons(fact.received_at);
        break;
    default:
        break;
    }
}

void input_step::apply_key_pressed(const input_fact &fact) noexcept {
    if (!is_tracked_key(fact)) {
        list(fact);
        return;
    }
    if (!m_held.press(key_slot_of(fact))) {
        return;
    }
    if (is_counted_key(fact.key)) {
        ++m_current.key_presses[static_cast<std::size_t>(fact.key)];
    }
    list(fact);
}

void input_step::apply_key_released(const input_fact &fact) noexcept {
    if (!is_tracked_key(fact)) {
        list(fact);
        return;
    }
    if (!m_held.release(key_slot_of(fact))) {
        return;
    }
    if (is_counted_key(fact.key)) {
        ++m_current.key_releases[static_cast<std::size_t>(fact.key)];
    }
    list(fact);
}

// Only a key that is down, and not a modifier, repeats; only once per key per step (I7, I11).
void input_step::apply_repeat(const input_fact &fact) noexcept {
    if (modifier_bit(fact.key).has_value() || !m_held.is_down(key_slot_of(fact))) {
        return;
    }
    if (!m_repeated.press(key_slot_of(fact))) {
        return;
    }
    if (is_counted_key(fact.key)) {
        ++m_current.key_repeats[static_cast<std::size_t>(fact.key)];
    }
    list(fact);
}

void input_step::apply_button(const input_fact &fact, bool pressed) noexcept {
    if (!is_tracked_button(fact)) {
        list(fact);
        return;
    }
    const bool changed =
        pressed ? m_held.press(button_slot_of(fact)) : m_held.release(button_slot_of(fact));
    if (!changed) {
        return;
    }
    if (is_counted_button(fact.button)) {
        const auto index = static_cast<std::size_t>(fact.button);
        ++(pressed ? m_current.button_presses : m_current.button_releases)[index];
    }
    list(fact);
}

void input_step::apply_focus_lost(const input_fact &fact) noexcept {
    m_focused = false;
    release_held_keys(fact.received_at);
    release_held_buttons(fact.received_at);
    list(fact);
}

void input_step::release_held_keys(gltfx_time_point when) noexcept {
    std::array<input_fact, 16> buffer{};
    std::size_t written = 0;
    do {
        written = cancel_keys(m_held, when, buffer);
        for (std::size_t i = 0; i < written; ++i) {
            take_canceled(buffer[i]);
        }
    } while (written == buffer.size());
}

void input_step::release_held_buttons(gltfx_time_point when) noexcept {
    std::array<input_fact, 16> buffer{};
    std::size_t written = 0;
    do {
        written = cancel_buttons(m_held, when, buffer);
        for (std::size_t i = 0; i < written; ++i) {
            take_canceled(buffer[i]);
        }
    } while (written == buffer.size());
}

// A canceled release is a release and a canceled release, in the step and in the list.
void input_step::take_canceled(const input_fact &fact) noexcept {
    const auto key_index = static_cast<std::size_t>(fact.key);
    const auto button_index = static_cast<std::size_t>(fact.button);
    if (fact.kind == input_fact_kind::key_released && is_counted_key(fact.key)) {
        ++m_current.key_releases[key_index];
        ++m_current.key_canceled[key_index];
    }
    if (fact.kind == input_fact_kind::mouse_button_released && is_counted_button(fact.button)) {
        ++m_current.button_releases[button_index];
        ++m_current.button_canceled[button_index];
    }
    list(fact);
}

} // namespace glintfx
