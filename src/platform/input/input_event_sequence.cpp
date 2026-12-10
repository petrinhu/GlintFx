// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/input/input_event_sequence.hpp"

#include <new>
#include <utility>

// platform/input/input_event_sequence.cpp - atom 9 of INPUT-SEQUENCE-CORE. Storage comes from a
// nothrow allocation, so nothing crosses the public API as an exception (GL-22).

namespace glintfx {

namespace {

std::unique_ptr<gltfx_input_event[]> allocate_slots(std::size_t count) noexcept {
    return std::unique_ptr<gltfx_input_event[]>(new (std::nothrow) gltfx_input_event[count]{});
}

gltfx_input_event make_event(std::uint64_t sequence, const event_draft &draft) noexcept {
    gltfx_input_event event{};
    event.sequence = sequence;
    event.received_at = draft.received_at;
    event.kind = draft.kind;
    event.physical_key = draft.physical_key;
    event.mouse_button = draft.mouse_button;
    event.held_modifier_keys = draft.held_modifier_keys;
    event.canceled = draft.canceled;
    event.native_code = draft.native_code;
    event.mouse_pixel_position = draft.mouse_pixel_position;
    event.mouse_logical_position = draft.mouse_logical_position;
    event.wheel_notches = draft.wheel_notches;
    return event;
}

} // namespace

input_event_sequence::input_event_sequence(reserve_probe probe, void *context) noexcept
    : m_probe(probe), m_context(context), m_slots(allocate_slots(kStartCapacity + 1)) {
    if (!m_slots) {
        m_normal_capacity = 0;
    }
}

void input_event_sequence::start_step() noexcept {
    m_listed = 0;
    m_shown = 0;
    m_denied = false;
}

// Every event takes a number, listed or not. Once memory is refused, the step only numbers.
void input_event_sequence::append(const event_draft &draft) noexcept {
    const std::uint64_t sequence = m_next_sequence++;
    if (m_denied) {
        return;
    }
    if (m_listed == m_normal_capacity && !grow()) {
        m_denied = true;
        m_first_lost_at = draft.received_at;
        return;
    }
    m_slots[m_listed++] = make_event(sequence, draft);
}

void input_event_sequence::close_step(gltfx_time_point) noexcept {
    m_shown = m_listed;
    if (!m_denied || !m_slots) {
        return;
    }
    gltfx_input_event lost{};
    lost.sequence = m_next_sequence++;
    lost.received_at = m_first_lost_at;
    lost.kind = gltfx_input_event_kind::events_lost;
    m_slots[m_listed] = lost;
    m_shown = m_listed + 1;
}

std::span<const gltfx_input_event> input_event_sequence::events() const noexcept {
    return {m_slots.get(), m_shown};
}

// Doubles the list, asking the probe first. A refusal, or a failed allocation, answers false.
bool input_event_sequence::grow() noexcept {
    const std::size_t wanted = m_normal_capacity == 0 ? kStartCapacity : 2 * m_normal_capacity;
    if (!m_probe(m_context, wanted)) {
        return false;
    }
    std::unique_ptr<gltfx_input_event[]> bigger = allocate_slots(wanted + 1);
    if (!bigger) {
        return false;
    }
    for (std::size_t i = 0; i < m_listed; ++i) {
        bigger[i] = m_slots[i];
    }
    m_slots = std::move(bigger);
    m_normal_capacity = wanted;
    return true;
}

} // namespace glintfx
