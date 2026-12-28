// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "platform/input/input_step_roster.hpp"

// Counts an open loop on its window while the loop lives.
//
// mark() keeps a pointer to the window and adds one to its open_loops; the destructor takes
// that same one away. A loop that was never marked touches nothing, because the destructor
// tests the pointer first. Not copyable: a copy would subtract twice.
namespace glintfx {

class input_open_loop {
  public:
    input_open_loop() noexcept = default;
    input_open_loop(const input_open_loop &) = delete;
    input_open_loop &operator=(const input_open_loop &) = delete;
    ~input_open_loop() {
        if (m_member != nullptr) {
            m_member->open_loops -= 1;
        }
    }

    // Marks the window once: a second mark on the same loop is ignored, so one loop never
    // counts twice.
    void mark(input_step_member &member) noexcept {
        if (m_member != nullptr) {
            return;
        }
        m_member = &member;
        member.open_loops += 1;
    }

  private:
    input_step_member *m_member = nullptr;
};

} // namespace glintfx
