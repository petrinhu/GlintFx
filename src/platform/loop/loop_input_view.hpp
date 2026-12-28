// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <span>

#include <glintfx/core/time.hpp>
#include <glintfx/platform/input/input_event.hpp>

#include "platform/input/input_step.hpp"
#include "platform/input/input_step_roster.hpp"

// platform/loop/loop_input_view.hpp - the input as the loop sees it: the step's events for
// on_event, and the close of the step once per tick. It is the fifth port of loop_ports.hpp.
//
// close_step() closes this window's step and every window with no open loop (the roster's own
// rule, input_step_roster.hpp). The engine calls it once per successful step, after the clock read.
// events() is the list of the last closed step, good until the next close.
//
// It only refers to the three objects it is given; the window owns them, and the loop keeps the
// window alive (P10 in loop.hpp).
namespace glintfx::platform {

class loop_input_view {
  public:
    loop_input_view(input_step_roster &roster, input_step_member &member,
                    const input_step &step) noexcept
        : m_roster(roster), m_member(member), m_step(step) {}

    void close_step(gltfx_time_point now) noexcept { m_roster.close_after_step_of(m_member, now); }

    [[nodiscard]] std::span<const gltfx_input_event> events() const noexcept {
        return m_step.events();
    }

  private:
    input_step_roster &m_roster;
    input_step_member &m_member;
    const input_step &m_step;
};

} // namespace glintfx::platform
