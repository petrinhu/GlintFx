// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/motion_coalescer.hpp"

// platform/input/motion_coalescer.cpp - atom 8 of INPUT-SEQUENCE-CORE. Only moves are held back;
// any other fact reaches the caller through break_chain() and take_pending().

namespace glintfx {

bool motion_coalescer::absorb(const input_fact &fact) noexcept {
    if (fact.kind != input_fact_kind::mouse_moved) {
        return false;
    }
    if (m_chain_open && m_pending.has_value()) {
        m_pending = fact;
        return true;
    }
    m_pending = fact;
    m_chain_open = true;
    return false;
}

void motion_coalescer::break_chain() noexcept { m_chain_open = false; }

std::optional<input_fact> motion_coalescer::take_pending() noexcept {
    const std::optional<input_fact> taken = m_pending;
    m_pending.reset();
    m_chain_open = false;
    return taken;
}

} // namespace glintfx
