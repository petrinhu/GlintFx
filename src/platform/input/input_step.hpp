// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>

#include "platform/input/held_inputs.hpp"
#include "platform/input/input_event_sequence.hpp"
#include "platform/input/input_fact.hpp"
#include <glintfx/core/time.hpp>
#include <glintfx/core/vec2.hpp>

// platform/input/input_step.hpp - atom 12 of INPUT-SEQUENCE-CORE: one window's step. It applies
// the facts in arrival order (the state changes when a fact arrives, promise I3), counts them for
// the step, drops repeat requests that do not apply (I7), and stamps the last mouse position and
// the held modifiers on every event it produces (stamp). close() freezes the counts of the step;
// the queries read the last closed step. A repeat is counted per known key only.
// Button counts are NOT kept by this atom yet (declared in the commit): buttons are tracked as held
// state and their cancels are applied, but no count is exposed.

namespace glintfx {

class input_step {
  public:
    void apply(const input_fact &fact) noexcept;
    void close(gltfx_time_point now) noexcept;
    [[nodiscard]] event_draft stamp(const input_fact &fact) const noexcept;

    [[nodiscard]] std::uint32_t key_presses(gltfx_physical_key key) const noexcept;
    [[nodiscard]] std::uint32_t key_releases(gltfx_physical_key key) const noexcept;
    [[nodiscard]] std::uint32_t key_canceled_releases(gltfx_physical_key key) const noexcept;
    [[nodiscard]] std::uint32_t key_repeats(gltfx_physical_key key) const noexcept;
    [[nodiscard]] bool key_is_down(gltfx_physical_key key) const noexcept;
    [[nodiscard]] gltfx_vec2_screen mouse_pixel_position() const noexcept;

  private:
    struct step_counts {
        std::array<std::uint32_t, 256> presses{};
        std::array<std::uint32_t, 256> releases{};
        std::array<std::uint32_t, 256> canceled{};
        std::array<std::uint32_t, 256> repeats{};
    };

    void count_cancels(gltfx_time_point when) noexcept;
    void count_canceled_key(const input_fact &fact) noexcept;
    void apply_key_pressed(const input_fact &fact) noexcept;
    void apply_key_released(const input_fact &fact) noexcept;
    void apply_repeat(const input_fact &fact) noexcept;

    held_inputs m_held;
    step_counts m_current{};
    step_counts m_closed{};
    gltfx_vec2_screen m_mouse_pixel{};
    gltfx_vec2_screen m_mouse_logical{};
};

} // namespace glintfx
