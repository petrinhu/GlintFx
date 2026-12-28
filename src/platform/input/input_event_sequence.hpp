// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/input_event_sequence.hpp - atom 9 of INPUT-SEQUENCE-CORE (promises I1, I2, I10).
// Two lists per window: the open one takes events as they arrive, and close_step() swaps it with
// the closed one, which events() shows until the next close. Events that arrive between two closes
// wait for the next one. The lists start with 256 places each, and grow only by asking the probe;
// the constructor asks it once, for the first lists. When memory is refused, the rest of that step
// is numbered but not listed, and close_step() lists one events_lost after the last listed event,
// numbered right after the last lost one. Its place is reserved past the 256 of each list, and it
// is also kept in the object, so events() still shows it when no list could be allocated at all.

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

    void append(const event_draft &draft) noexcept;
    // The frame time is not needed here: events_lost carries the first lost event's time.
    void close_step(gltfx_time_point) noexcept;
    [[nodiscard]] std::span<const gltfx_input_event> events() const noexcept;

  private:
    static constexpr std::size_t kStartCapacity = 256;

    struct event_list {
        std::unique_ptr<gltfx_input_event[]> slots;
        std::size_t capacity = 0;
        std::size_t count = 0;
    };

    [[nodiscard]] bool grow_open() noexcept;

    reserve_probe m_probe;
    void *m_context;
    event_list m_open;
    event_list m_closed;
    std::uint64_t m_next_sequence = 1;
    bool m_denied = false;
    gltfx_time_point m_first_lost_at{};
    event_draft m_last_lost{};
    bool m_closed_has_lost = false;
    gltfx_input_event m_lost_event{};
};

} // namespace glintfx
