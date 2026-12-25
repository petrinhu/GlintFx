// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "platform/input/held_inputs.hpp"
#include "platform/input/input_event_sequence.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/input/motion_coalescer.hpp"
#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/platform/input/input_event.hpp>

// platform/input/input_step.hpp - atom 12 of INPUT-SEQUENCE-CORE, section 6.3 of ordem-nucleo.md.
// The one funnel of a window: it owns the held state, the counts, the pending move and the event
// list. A fact changes the state when it arrives; the counts and the list follow from that same
// change. A pending move is flushed, stamped, before any other fact changes anything. close()
// flushes the pending move, closes the event list and publishes the state, the counts and the mouse
// position of the step: every query below reads the last close, except is_held_now, which is live.
// RED STAGE: neutral bodies in input_step.cpp.

namespace glintfx {

class input_step {
  public:
    input_step() noexcept;
    explicit input_step(input_event_sequence::reserve_probe probe, void *context) noexcept;

    void apply(const input_fact &fact) noexcept;
    void close(gltfx_time_point now) noexcept;
    [[nodiscard]] std::span<const gltfx_input_event> events() const noexcept;
    [[nodiscard]] bool is_held_now(key_slot slot) const noexcept;

    [[nodiscard]] std::uint32_t key_presses(gltfx_physical_key key) const noexcept;
    [[nodiscard]] std::uint32_t key_releases(gltfx_physical_key key) const noexcept;
    [[nodiscard]] std::uint32_t key_canceled_releases(gltfx_physical_key key) const noexcept;
    [[nodiscard]] std::uint32_t key_repeats(gltfx_physical_key key) const noexcept;
    [[nodiscard]] bool key_is_down(gltfx_physical_key key) const noexcept;
    [[nodiscard]] std::uint32_t button_presses(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] std::uint32_t button_releases(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] std::uint32_t button_canceled_releases(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] bool button_is_down(gltfx_mouse_button button) const noexcept;
    [[nodiscard]] gltfx_vec2_screen mouse_pixel_position() const noexcept;
    [[nodiscard]] bool has_focus() const noexcept;
    [[nodiscard]] std::uint8_t held_modifiers() const noexcept;
    [[nodiscard]] bool mouse_is_inside_window() const noexcept;
    [[nodiscard]] gltfx_vec2_screen mouse_logical_position() const noexcept;
    [[nodiscard]] gltfx_vec2_screen wheel_notches_this_step() const noexcept;

  private:
    void flush_motion() noexcept;
    void list(const input_fact &fact) noexcept;
    [[nodiscard]] event_draft stamp(const input_fact &fact) const noexcept;
    void apply_non_motion(const input_fact &fact) noexcept;
    void apply_window_fact(const input_fact &fact) noexcept;
    void apply_key_pressed(const input_fact &fact) noexcept;
    void apply_key_released(const input_fact &fact) noexcept;
    void apply_repeat(const input_fact &fact) noexcept;
    void apply_button(const input_fact &fact, bool pressed) noexcept;
    void apply_focus_lost(const input_fact &fact) noexcept;
    void release_held_keys(gltfx_time_point when) noexcept;
    void release_held_buttons(gltfx_time_point when) noexcept;
    void take_canceled(const input_fact &fact) noexcept;

    struct step_counts {
        std::array<std::uint32_t, 256> key_presses{};
        std::array<std::uint32_t, 256> key_releases{};
        std::array<std::uint32_t, 256> key_canceled{};
        std::array<std::uint32_t, 256> key_repeats{};
        std::array<std::uint32_t, 33> button_presses{};
        std::array<std::uint32_t, 33> button_releases{};
        std::array<std::uint32_t, 33> button_canceled{};
    };

    input_event_sequence m_events;
    motion_coalescer m_motion;
    held_inputs m_held;
    held_inputs m_repeated;
    step_counts m_current{};
    step_counts m_published{};
    held_inputs m_published_held;
    gltfx_vec2_screen m_mouse_pixel{};
    gltfx_vec2_screen m_mouse_logical{};
    gltfx_vec2_screen m_published_pixel{};
    bool m_focused = false;
    bool m_inside = false;
    gltfx_vec2_screen m_wheel_current{};
    bool m_published_focused = false;
    bool m_published_inside = false;
    std::uint8_t m_published_modifiers = 0;
    gltfx_vec2_screen m_published_logical{};
    gltfx_vec2_screen m_published_wheel{};
};

} // namespace glintfx
