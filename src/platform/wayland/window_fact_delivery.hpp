// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/time.hpp>

#include "platform/input/input_fact.hpp"
#include "platform/input/input_step_roster.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/window_input.hpp"

namespace glintfx::platform {

// Atom 6 (INPUT-EVENTS, ordem section 3.1): carries each fact from the seat to the window it
// belongs to, by the window's id in the roster. It also keeps the last repeat rate the seat
// announced: a window that opens after the announcement gets it from give_current_rate(), because
// the compositor announces the rate once.
//
// The roster and the sink both point at this object, so it stays where it was built.
class window_fact_delivery {
  public:
    explicit window_fact_delivery(input_step_roster &roster) noexcept;
    window_fact_delivery(const window_fact_delivery &) = delete;
    window_fact_delivery &operator=(const window_fact_delivery &) = delete;
    window_fact_delivery(window_fact_delivery &&) = delete;
    window_fact_delivery &operator=(window_fact_delivery &&) = delete;
    ~window_fact_delivery() = default;

    // The seat's sink. Its context is this object.
    [[nodiscard]] input_fact_sink sink() noexcept;

    // Gives a window that is being attached the repeat rate the seat announced last. Does nothing
    // while no rate has been announced.
    void give_current_rate(wayland_window_input &input) const noexcept;

  private:
    static void deliver(void *context, std::uint32_t window, const input_fact &fact) noexcept;
    static void repeat_changed(void *context, std::uint32_t rate_per_s,
                               gltfx_duration delay) noexcept;
    static void give_rate_to_member(void *context, input_step_member &member) noexcept;

    input_step_roster &m_roster;
    std::uint32_t m_rate_per_s = 0;
    gltfx_duration m_delay{};
    bool m_rate_known = false;
};

} // namespace glintfx::platform
