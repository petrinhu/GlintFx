// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_slot.hpp"
#include "platform/input/physical_key_modifiers.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/missed_key_release.hpp"
#include "platform/win32/modifier_virtual_key.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// missed_key_release_test.cpp - WIN-INPUT atom 6 (P, pure). Finds the release the system did
// not announce. Silent keys (Shift, Win, the inherited modifiers) are checked at every step;
// every key is checked only at the size-loop end (I14), so a release still queued never
// comes out of order at an ordinary step.

namespace {

using glintfx::gltfx_physical_key;
using glintfx::key_slot;
using glintfx::platform::key_state_reader;
using glintfx::platform::missed_key_release;
using glintfx::platform::missed_key_scope;

struct fake_keyboard {
    bool down[256]{};
};

// NOLINTNEXTLINE(misc-const-correctness) reason: route callbacks take void*, not const
bool fake_is_down(void *context, int virtual_key) noexcept {
    const auto *keyboard = static_cast<const fake_keyboard *>(context);
    return virtual_key >= 0 && virtual_key < 256 && keyboard->down[virtual_key];
}

key_slot slot(gltfx_physical_key key, std::uint32_t native) { return key_slot{key, native}; }

} // namespace

GLINTFX_TEST(an_inherited_modifier_released_elsewhere_is_recovered) {
    missed_key_release missed;
    missed.inherit_modifiers(glintfx::modifier_bit(gltfx_physical_key::left_shift).value_or(0));
    fake_keyboard keyboard{}; // Shift is up now: its release went to another window
    const key_state_reader keys{&keyboard, &fake_is_down};

    std::array<key_slot, 8> out{};
    const std::size_t recovered = missed.take(keys, missed_key_scope::silent_keys, out);
    GLINTFX_CHECK_EQ(recovered, 1U);
    GLINTFX_CHECK(out[0].key == gltfx_physical_key::left_shift);
}

GLINTFX_TEST(a_shift_held_at_gain_comes_from_its_own_side) {
    missed_key_release missed;
    missed.inherit_modifiers(glintfx::modifier_bit(gltfx_physical_key::right_shift).value_or(0));
    GLINTFX_CHECK(missed.is_held(slot(gltfx_physical_key::right_shift, 0)));
    GLINTFX_CHECK(!missed.is_held(slot(gltfx_physical_key::left_shift, 0)));

    // The right Shift is still down: nothing is recovered, and it stays held.
    fake_keyboard keyboard{};
    keyboard.down[glintfx::platform::virtual_key_of(gltfx_physical_key::right_shift)] = true;
    const key_state_reader keys{&keyboard, &fake_is_down};
    std::array<key_slot, 8> out{};
    GLINTFX_CHECK_EQ(missed.take(keys, missed_key_scope::silent_keys, out), 0U);
}

GLINTFX_TEST(returning_by_alt_tab_does_not_bring_alt_down) {
    // Alt went up in the other window before it lost focus (D2): the gain inherits nothing.
    missed_key_release missed;
    missed.inherit_modifiers(0);
    GLINTFX_CHECK(!missed.is_held(slot(gltfx_physical_key::left_alt, 0)));
    GLINTFX_CHECK(!missed.is_held(slot(gltfx_physical_key::right_alt, 0)));
}

GLINTFX_TEST(a_missed_release_of_an_ordinary_key_is_recovered_at_every_key_scope) {
    missed_key_release missed;
    missed.key_pressed(slot(gltfx_physical_key::letter_a, 0x1E), 0x41);
    fake_keyboard keyboard{}; // A is up, its release never came
    const key_state_reader keys{&keyboard, &fake_is_down};

    std::array<key_slot, 8> out{};
    GLINTFX_CHECK_EQ(missed.take(keys, missed_key_scope::every_key, out), 1U);
    GLINTFX_CHECK(out[0].key == gltfx_physical_key::letter_a);
    GLINTFX_CHECK(!missed.is_held(slot(gltfx_physical_key::letter_a, 0x1E)));
}

GLINTFX_TEST(silent_scope_leaves_an_ordinary_key_alone) {
    // Only the every-key check at the size-loop end may recover an ordinary key.
    missed_key_release missed;
    missed.key_pressed(slot(gltfx_physical_key::letter_a, 0x1E), 0x41);
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};

    std::array<key_slot, 8> out{};
    GLINTFX_CHECK_EQ(missed.take(keys, missed_key_scope::silent_keys, out), 0U);
    GLINTFX_CHECK(missed.is_held(slot(gltfx_physical_key::letter_a, 0x1E)));
}

GLINTFX_TEST(two_unnamed_keys_held_together_both_come_up) {
    // Two keys the layout does not name: they must not share one slot. Each is told apart by
    // its native code (0 to 0x2FF), as held_inputs does.
    missed_key_release missed;
    missed.key_pressed(slot(gltfx_physical_key::unknown, 0x241), 0x41);
    missed.key_pressed(slot(gltfx_physical_key::unknown, 0x242), 0x42);
    GLINTFX_CHECK(missed.is_held(slot(gltfx_physical_key::unknown, 0x241)));
    GLINTFX_CHECK(missed.is_held(slot(gltfx_physical_key::unknown, 0x242)));

    fake_keyboard keyboard{}; // both are up now
    const key_state_reader keys{&keyboard, &fake_is_down};
    std::array<key_slot, 8> out{};
    GLINTFX_CHECK_EQ(missed.take(keys, missed_key_scope::every_key, out), 2U);
    GLINTFX_CHECK(!missed.is_held(slot(gltfx_physical_key::unknown, 0x241)));
    GLINTFX_CHECK(!missed.is_held(slot(gltfx_physical_key::unknown, 0x242)));
}

#endif // defined(_WIN32)
