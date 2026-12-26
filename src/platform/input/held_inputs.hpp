// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstdint>

#include "platform/input/input_slot.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// platform/input/held_inputs.hpp - atom 6 of INPUT-SEQUENCE-CORE: what is held down right now.
// Known keys, unknown keys (by native code below 1024), known buttons and unknown buttons live in
// separate fixed-size sets (K3): no allocation, and no mixing between a key and a button.

namespace glintfx {

class held_inputs {
  public:
    // Each answers whether the state changed.
    [[nodiscard]] bool press(key_slot slot) noexcept;
    [[nodiscard]] bool release(key_slot slot) noexcept;
    [[nodiscard]] bool press(button_slot slot) noexcept;
    [[nodiscard]] bool release(button_slot slot) noexcept;

    // Whether the key or the button is held at this moment.
    [[nodiscard]] bool is_down(key_slot slot) const noexcept;
    [[nodiscard]] bool is_down(button_slot slot) const noexcept;

    // The modifiers held now, one bit each, as held_modifier_keys of gltfx_input_event.
    [[nodiscard]] std::uint8_t modifier_bits() const noexcept;

  private:
    bool change_key(key_slot slot, bool on) noexcept;
    bool change_known_key(gltfx_physical_key key, bool on) noexcept;
    bool change_button(button_slot slot, bool on) noexcept;

    std::array<std::uint64_t, 4> m_known_keys{};
    std::array<std::uint64_t, 16> m_unknown_keys{};
    std::uint64_t m_known_buttons = 0;
    std::array<std::uint64_t, 16> m_unknown_buttons{};
    std::uint8_t m_modifier_bits = 0;
};

} // namespace glintfx
