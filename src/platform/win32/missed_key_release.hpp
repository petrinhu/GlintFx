// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#if defined(_WIN32)

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/input/input_slot.hpp"
#include "platform/win32/key_state_reader.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// platform/win32/missed_key_release.hpp - WIN-INPUT atom 6. Keeps the keys the window has
// delivered as pressed, and finds the release the system did not announce (the release went to
// another window, or was lost). Fixed table indexed by physical key, no allocation.
namespace glintfx::platform {

enum class missed_key_scope : std::uint8_t {
    silent_keys, // Shift, Win and the inherited modifiers: checked at every step
    every_key,   // every key: checked only at the size-loop end (WM_EXITSIZEMOVE, I14)
};

class missed_key_release {
  public:
    void key_pressed(key_slot slot, int virtual_key) noexcept;
    void key_released(key_slot slot) noexcept;

    // The modifiers held when the window gained focus, from their own sides.
    void inherit_modifiers(std::uint8_t bits) noexcept;

    [[nodiscard]] bool is_held(key_slot slot) const noexcept;

    // Writes each key the system reports up, within the scope, to `out`; returns the count.
    [[nodiscard]] std::size_t take(const key_state_reader &keys, missed_key_scope scope,
                                   std::span<key_slot> out) noexcept;

    void clear() noexcept;

  private:
    struct entry {
        bool held = false;
        bool inherited = false;
        gltfx_physical_key key = gltfx_physical_key::unknown;
        int virtual_key = 0;
        std::uint32_t native_code = 0;
    };

    // A named key is found by its physical key. A key the layout does not name is found by its
    // native code (0 to 0x2FF), as held_inputs does: two unnamed keys must not share one slot.
    [[nodiscard]] const entry *find(key_slot slot) const noexcept;
    [[nodiscard]] entry *find_mutable(key_slot slot) noexcept;

    std::array<entry, 256> m_named{};
    std::array<entry, 0x300> m_unnamed{};
};

} // namespace glintfx::platform

#endif // defined(_WIN32)
