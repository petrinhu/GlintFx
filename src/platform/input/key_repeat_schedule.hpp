// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <optional>

#include "platform/input/input_slot.hpp"
#include <glintfx/core/time.hpp>

// platform/input/key_repeat_schedule.hpp - atom 10 of INPUT-SEQUENCE-CORE (promises I7 and K1).
// Only the last key pressed repeats, never a modifier. Repeats fall on the grid
// press + delay + k * interval, with the origin kept when the rate changes. Intervals that passed
// while the program was not asking are not caught up: due() answers at most one repeat per call,
// and the next one is the first grid point after now.

namespace glintfx {

class key_repeat_schedule {
  public:
    void configure(std::uint32_t rate_per_s, gltfx_duration delay) noexcept;
    void key_pressed(key_slot slot, gltfx_time_point when) noexcept;
    void key_released(key_slot slot) noexcept;
    [[nodiscard]] std::optional<key_slot> due(gltfx_time_point now) noexcept;

  private:
    [[nodiscard]] std::int64_t first_point_after(std::int64_t now) const noexcept;

    bool m_running = false;
    key_slot m_key{};
    std::int64_t m_origin = 0;
    std::int64_t m_delay = 0;
    std::int64_t m_interval = 0;
    std::int64_t m_next_due = 0;
    std::int64_t m_last_now = 0;
};

} // namespace glintfx
