// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/input_event_sequence.hpp"

#include <new>
#include <utility>

// platform/input/input_event_sequence.cpp - atom 9 of INPUT-SEQUENCE-CORE, section 6.1. Storage
// comes from nothrow allocations, so no exception crosses the public API (GL-22).

namespace glintfx {

namespace {

// A list with room for `wanted` events plus one reserved place for events_lost.
std::unique_ptr<gltfx_input_event[]> allocate_slots(std::size_t wanted) noexcept {
    return std::unique_ptr<gltfx_input_event[]>(new (std::nothrow) gltfx_input_event[wanted + 1]{});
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

// The state is the one after the last lost event, so the lost event and the queries agree.
gltfx_input_event lost_event(std::uint64_t sequence, gltfx_time_point first_lost_at,
                             const event_draft &last_lost) noexcept {
    gltfx_input_event lost{};
    lost.sequence = sequence;
    lost.received_at = first_lost_at;
    lost.kind = gltfx_input_event_kind::events_lost;
    lost.held_modifier_keys = last_lost.held_modifier_keys;
    lost.mouse_pixel_position = last_lost.mouse_pixel_position;
    lost.mouse_logical_position = last_lost.mouse_logical_position;
    return lost;
}

} // namespace

// Both lists are allocated together, or neither is: a list alone would break the swap in
// close_step.
input_event_sequence::input_event_sequence(reserve_probe probe, void *context) noexcept
    : m_probe(probe), m_context(context) {
    if (!m_probe(m_context, kStartCapacity)) {
        return;
    }
    std::unique_ptr<gltfx_input_event[]> open = allocate_slots(kStartCapacity);
    std::unique_ptr<gltfx_input_event[]> closed = allocate_slots(kStartCapacity);
    if (open && closed) {
        m_open = event_list{std::move(open), kStartCapacity, 0};
        m_closed = event_list{std::move(closed), kStartCapacity, 0};
    }
}

// Every event takes a number, listed or not. Once memory is refused, the step only numbers.
void input_event_sequence::append(const event_draft &draft) noexcept {
    const std::uint64_t sequence = m_next_sequence++;
    if (m_denied) {
        m_last_lost = draft;
        return;
    }
    if (m_open.count == m_open.capacity && !grow_open()) {
        m_denied = true;
        m_first_lost_at = draft.received_at;
        m_last_lost = draft;
        return;
    }
    m_open.slots[m_open.count++] = make_event(sequence, draft);
}

// The open list becomes the closed one, which events() shows; the old closed storage is reused as
// the next open list. A step allocates only past 256 events, since each list grows on its own.
void input_event_sequence::close_step(gltfx_time_point) noexcept {
    m_closed_has_lost = m_denied;
    if (m_denied) {
        m_lost_event = lost_event(m_next_sequence++, m_first_lost_at, m_last_lost);
        if (m_open.slots) {
            m_open.slots[m_open.count] = m_lost_event;
        }
    }
    std::swap(m_open, m_closed);
    if (m_closed_has_lost && m_closed.slots) {
        ++m_closed.count;
    }
    m_open.count = 0;
    m_denied = false;
}

std::span<const gltfx_input_event> input_event_sequence::events() const noexcept {
    if (m_closed.slots) {
        return {m_closed.slots.get(), m_closed.count};
    }
    if (m_closed_has_lost) {
        return {&m_lost_event, 1};
    }
    return {};
}

// Doubles the open list, asking the probe first. A refusal, or a failed allocation, answers false.
bool input_event_sequence::grow_open() noexcept {
    const std::size_t wanted = m_open.capacity == 0 ? kStartCapacity : 2 * m_open.capacity;
    if (!m_probe(m_context, wanted)) {
        return false;
    }
    std::unique_ptr<gltfx_input_event[]> slots = allocate_slots(wanted);
    if (!slots) {
        return false;
    }
    for (std::size_t i = 0; i < m_open.count; ++i) {
        slots[i] = m_open.slots[i];
    }
    m_open = event_list{std::move(slots), wanted, m_open.count};
    return true;
}

} // namespace glintfx
