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

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/key_message.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/keys_down_before_focus.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// keys_down_before_focus_test.cpp - WIN-INPUT atom 5 (D1, P, pure). Keys already down
// when the window gains focus are ignored until they come up. The virtual key only
// asks; the identity is the scan code with the extended bit (plano-entrada.md, 11.3 D1).

namespace {

using glintfx::gltfx_physical_key;
using glintfx::platform::key_message;
using glintfx::platform::key_state_reader;
using glintfx::platform::keys_down_before_focus;

struct fake_keyboard {
    bool down[256]{};
};

// NOLINTNEXTLINE(misc-const-correctness) reason: route callbacks take void*, not const
bool fake_is_down(void *context, int virtual_key) noexcept {
    const auto *keyboard = static_cast<const fake_keyboard *>(context);
    return virtual_key >= 0 && virtual_key < 256 && keyboard->down[virtual_key];
}

key_message press(int virtual_key, std::uint32_t native, bool repeated) {
    key_message m{};
    m.virtual_key = virtual_key;
    m.native_code = native;
    m.repeated = repeated;
    m.released = false;
    return m;
}

key_message release(int virtual_key, std::uint32_t native) {
    key_message m{};
    m.virtual_key = virtual_key;
    m.native_code = native;
    m.released = true;
    return m;
}

} // namespace

GLINTFX_TEST(key_down_before_focus_is_ignored_with_and_without_the_repeat_bit) {
    fake_keyboard keyboard{};
    keyboard.down[0x41] = true; // A was already down at the focus gain
    const key_state_reader keys{&keyboard, &fake_is_down};
    keys_down_before_focus noted;
    noted.read(keys);

    GLINTFX_CHECK(noted.swallows(press(0x41, 0x1E, false)));
    GLINTFX_CHECK(noted.swallows(press(0x41, 0x1E, true)));
}

GLINTFX_TEST(it_works_again_after_release) {
    fake_keyboard keyboard{};
    keyboard.down[0x41] = true;
    const key_state_reader keys{&keyboard, &fake_is_down};
    keys_down_before_focus noted;
    noted.read(keys);
    GLINTFX_CHECK(noted.swallows(press(0x41, 0x1E, false)));

    // The release is ignored too (it has no press to pair with), and it frees the key.
    keyboard.down[0x41] = false;
    GLINTFX_CHECK(noted.swallows(release(0x41, 0x1E)));
    GLINTFX_CHECK(!noted.swallows(press(0x41, 0x1E, false)));
}

GLINTFX_TEST(a_lost_release_does_not_mute_the_key) {
    fake_keyboard keyboard{};
    keyboard.down[0x41] = true;
    const key_state_reader keys{&keyboard, &fake_is_down};
    keys_down_before_focus noted;
    noted.read(keys);
    GLINTFX_CHECK(noted.swallows(press(0x41, 0x1E, false)));

    // The system says A is up, but its release never arrived: the next step forgets it.
    keyboard.down[0x41] = false;
    noted.forget_released(keys);
    GLINTFX_CHECK(!noted.swallows(press(0x41, 0x1E, false)));
}

GLINTFX_TEST(the_other_key_with_the_same_virtual_key_is_delivered) {
    // Enter and the keypad Enter share VK_RETURN (13); they differ by the extended bit.
    fake_keyboard keyboard{};
    keyboard.down[VK_RETURN] = true;
    const key_state_reader keys{&keyboard, &fake_is_down};
    keys_down_before_focus noted;
    noted.read(keys);

    GLINTFX_CHECK(noted.swallows(press(VK_RETURN, 0x1C, false)));   // the owner: ignored
    GLINTFX_CHECK(!noted.swallows(press(VK_RETURN, 0x11C, false))); // keypad Enter: delivered
}

#endif // defined(_WIN32)
