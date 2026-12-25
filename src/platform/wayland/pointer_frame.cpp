// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/pointer_frame.hpp"

#include "platform/input/input_fact.hpp"

// pointer_frame.cpp - see pointer_frame.hpp.

namespace glintfx::platform {

bool pointer_frame::add(const input_fact &fact) noexcept {
    if (m_count == k_capacity) {
        return false;
    }
    m_facts[m_count] = fact;
    ++m_count;
    return true;
}

} // namespace glintfx::platform
