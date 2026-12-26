// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <span>

#include "platform/input/input_fact.hpp"

// platform/wayland/pointer_frame.hpp - WL-POINTER atom 8 (ordem-wl-entrada.md section
// 2.2): the facts of one wl_pointer group, kept in arrival order until its frame event.
// There are k_capacity fixed places. A full frame refuses the next fact and keeps the ones
// it has; nothing is dropped silently, because add() says so.

namespace glintfx::platform {

class pointer_frame {
  public:
    static constexpr std::size_t k_capacity = 16;

    // False when the frame is full; the fact is not stored.
    [[nodiscard]] bool add(const input_fact &fact) noexcept;

    [[nodiscard]] std::span<const input_fact> facts() const noexcept {
        return {m_facts.data(), m_count};
    }

    void clear() noexcept { m_count = 0; }

  private:
    std::array<input_fact, k_capacity> m_facts{};
    std::size_t m_count = 0;
};

} // namespace glintfx::platform
