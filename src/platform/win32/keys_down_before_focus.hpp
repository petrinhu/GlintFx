// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#if defined(_WIN32)

#include <array>
#include <cstdint>

#include "platform/win32/key_message.hpp"
#include "platform/win32/key_state_reader.hpp"

// platform/win32/keys_down_before_focus.hpp - WIN-INPUT atom 5 (D1). A key that was already
// down when the window gained focus is ignored until it comes up: its press, its repeats, and
// its release (which has no press to pair with). The virtual key only ASKS the system; the
// identity is the scan code with the extended bit, learned from the first press (the owner).
// A fixed table of 256 entries, one per virtual key, no allocation.
//
// Modifiers and the mouse buttons (1, 2, 4, 5, 6) stay out: modifiers follow the inherited
// modifier rule (missed_key_release), and buttons belong to the pointer.
namespace glintfx::platform {

class keys_down_before_focus {
  public:
    // Called once at the focus gain: notes every non-modifier key the system reports down.
    void read(const key_state_reader &keys) noexcept;

    // True when the message belongs to a noted key and must not reach the input step.
    [[nodiscard]] bool swallows(const key_message &message) noexcept;

    // Called at each step: a noted key the system reports up is forgotten, so a lost
    // release cannot mute the key for good.
    void forget_released(const key_state_reader &keys) noexcept;

    void clear() noexcept;

  private:
    struct entry {
        bool noted = false;
        bool has_owner = false;
        std::uint32_t owner_native = 0;
    };
    std::array<entry, 256> m_entries{};
};

} // namespace glintfx::platform

#endif // defined(_WIN32)
