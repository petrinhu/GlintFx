// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <optional>

#include <glintfx/core/time.hpp>

#include "platform/input/input_fact.hpp"
#include "platform/input/input_slot.hpp"
#include "platform/input/input_step.hpp"
#include "platform/input/key_repeat_schedule.hpp"
#include "platform/window/window_state.hpp"

// platform/wayland/window_input.hpp - WL-KEYBOARD atom 6 (ordem-wl-entrada.md section 2.1,
// rules 6 and 9). One per window: it owns the input_step of the window and the key repeat.
// Rule 9: the pixel position of a fact is its logical position times the window's size ratio
// (pixel over logical, per axis; 1 when the logical size is zero); window_state knows the ratio,
// the adapters do not. Rule 6: a new key that is not a modifier feeds the repeat; close_step
// asks the repeat once, applies the repeat request, and closes the step. A focus loss stops the
// repeat of the key that was held.

namespace glintfx::platform {

class wayland_window_input {
  public:
    explicit wayland_window_input(const window_state &state) noexcept;

    void apply(const input_fact &fact) noexcept;
    void configure_repeat(std::uint32_t rate_per_s, gltfx_duration delay) noexcept;
    void close_step(gltfx_time_point now) noexcept;
    [[nodiscard]] const input_step &step() const noexcept { return m_step; }

  private:
    [[nodiscard]] gltfx_vec2_screen pixel_of(gltfx_vec2_screen logical) const noexcept;
    void feed_repeat(const input_fact &fact) noexcept;
    void stop_repeat() noexcept;

    const window_state &m_state;
    input_step m_step;
    key_repeat_schedule m_repeat;
    std::optional<key_slot> m_repeating; // the last key pressed: what a focus loss stops
};

} // namespace glintfx::platform
