// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/key_state_reader.hpp"

// key_state_reader_test.cpp - WIN-INPUT commit 2, atom 2 (P, pure). The reader
// is an injected function pointer, so every case runs with a fake keyboard and
// no operating system. The system reader itself is proved by the Windows CI only.

namespace {

struct fake_keyboard {
    int down_virtual_key = -1;
    int asked_virtual_key = -1;
};

bool fake_is_down(void *context, int virtual_key) noexcept {
    auto *keyboard = static_cast<fake_keyboard *>(context);
    keyboard->asked_virtual_key = virtual_key;
    return virtual_key == keyboard->down_virtual_key;
}

} // namespace

GLINTFX_TEST(a_fake_reader_answers_for_the_asked_virtual_key_only) {
    fake_keyboard keyboard{};
    keyboard.down_virtual_key = 0xA2;
    const glintfx::platform::key_state_reader reader{&keyboard, &fake_is_down};

    GLINTFX_CHECK(reader.is_down(0xA2));
    GLINTFX_CHECK(!reader.is_down(0xA3));
    GLINTFX_CHECK_EQ(keyboard.asked_virtual_key, 0xA3);
}

GLINTFX_TEST(a_reader_with_no_handler_reports_nothing_down) {
    // A default-constructed reader has no function: it must never call through
    // a null pointer, and it reports every key as up.
    const glintfx::platform::key_state_reader reader{};
    GLINTFX_CHECK(!reader.is_down(0x41));
}
