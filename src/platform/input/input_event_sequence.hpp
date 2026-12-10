// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include "platform/input/input_event.hpp"
#include "platform/input/physical_key.hpp"
#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>

// platform/input/input_event_sequence.hpp - atom 9 of INPUT-SEQUENCE-CORE (promises I2 and I10).
// It numbers, lists and keeps the events of one window, one step at a time. The list starts with
// 256 places, and grows only by asking the probe; the probe answers false when memory is refused.
// After the first refusal, the rest of that step is numbered but not listed, and close_step()
// lists one events_lost in a place reserved outside the 256 (its number follows the last lost
// one; its received_at is the first lost one's). The probe is never called again in that step.
// A declared limit: if the constructor cannot even allocate the first list, the list stays empty
// and events_lost is not listed either.

namespace glintfx {

// The event without its sequence number: the sequence numbers it when it is appended.
struct event_draft {
    gltfx_time_point received_at{};
    gltfx_input_event_kind kind = gltfx_input_event_kind::unknown;
    gltfx_physical_key physical_key = gltfx_physical_key::unknown;
    gltfx_mouse_button mouse_button = gltfx_mouse_button::none;
    std::uint8_t held_modifier_keys = 0;
    bool canceled = false;
    std::uint32_t native_code = 0;
    gltfx_vec2_screen mouse_pixel_position{};
    gltfx_vec2_screen mouse_logical_position{};
    gltfx_vec2_screen wheel_notches{};
};

class input_event_sequence {
  public:
    using reserve_probe = bool (*)(void *context, std::size_t wanted) noexcept;

    explicit input_event_sequence(reserve_probe probe, void *context) noexcept;

    void start_step() noexcept;
    void append(const event_draft &draft) noexcept;
    // The frame time is not needed here: events_lost carries the first lost event's time.
    void close_step(gltfx_time_point) noexcept;
    [[nodiscard]] std::span<const gltfx_input_event> events() const noexcept;

  private:
    static constexpr std::size_t kStartCapacity = 256;

    [[nodiscard]] bool grow() noexcept;

    reserve_probe m_probe;
    void *m_context;
    // kStartCapacity places for listed events, then one reserved place for events_lost.
    std::unique_ptr<gltfx_input_event[]> m_slots;
    std::size_t m_normal_capacity = kStartCapacity;
    std::size_t m_listed = 0;
    std::size_t m_shown = 0;
    std::uint64_t m_next_sequence = 1;
    bool m_denied = false;
    gltfx_time_point m_first_lost_at{};
};

} // namespace glintfx
