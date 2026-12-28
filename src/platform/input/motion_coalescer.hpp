// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <optional>

#include "platform/input/input_fact.hpp"

// platform/input/motion_coalescer.hpp - atom 8 of INPUT-SEQUENCE-CORE (promise I8): consecutive
// moves with no other event between them may become one, carrying the last position (promise I8).
// Contract: absorb() of a move with an open chain replaces the pending move and answers true; a
// move that opens a chain answers false. break_chain() closes the chain for any other event and
// for the end of the step. take_pending() hands the pending move out and clears it. The caller
// takes the pending before a new chain starts after a break.

namespace glintfx {

class motion_coalescer {
  public:
    [[nodiscard]] bool absorb(const input_fact &fact) noexcept;
    void break_chain() noexcept;
    [[nodiscard]] std::optional<input_fact> take_pending() noexcept;

  private:
    std::optional<input_fact> m_pending;
    bool m_chain_open = false;
};

} // namespace glintfx
