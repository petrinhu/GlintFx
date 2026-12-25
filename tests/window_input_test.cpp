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
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/window_input.hpp"
#include "platform/win32/window_message.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// window_input_test.cpp - WIN-INPUT atom 8 (P, pure). One window's input: it owns the input
// step, receives the message through its route, and decides what the system gets back. A
// system key still reaches DefWindowProcW (Alt+F4, Alt+Tab); a plain key is consumed.

namespace {

using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::platform::key_state_reader;
using glintfx::platform::keyboard_sources;
using glintfx::platform::win32_input_route;
using glintfx::platform::win32_window_message;
using glintfx::platform::window_input;

struct fake_keyboard {
    bool down[256]{};
};

// NOLINTNEXTLINE(misc-const-correctness) reason: route callbacks take void*, not const
bool fake_is_down(void *context, int virtual_key) noexcept {
    const auto *keyboard = static_cast<const fake_keyboard *>(context);
    return virtual_key >= 0 && virtual_key < 256 && keyboard->down[virtual_key];
}

UINT fake_vk_to_vsc(UINT code, UINT map_type) noexcept {
    if (code == 0x41 && map_type == 4) {
        return 0x1E;
    }
    if (code == VK_F4 && map_type == 4) {
        return 0x3E;
    }
    return 0;
}

bool no_next_message(HWND, MSG &) noexcept { return false; }

LONG zero_time() noexcept { return 0; }

LPARAM key_lparam(UINT scan) {
    return static_cast<LPARAM>(static_cast<std::uint64_t>(scan) << 16U);
}

keyboard_sources sources_for(const key_state_reader &keys) noexcept {
    return keyboard_sources{keys, &fake_vk_to_vsc, &no_next_message, &zero_time};
}

win32_window_message message(UINT msg, WPARAM wparam, LPARAM lparam) {
    return win32_window_message{nullptr, msg, wparam, lparam, 96};
}

} // namespace

GLINTFX_TEST(a_plain_key_is_a_fact_and_is_consumed) {
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    window_input input{sources_for(keys)};
    const win32_input_route route = input.route();

    LRESULT out = 1;
    GLINTFX_CHECK(route.handle(route.context, message(WM_KEYDOWN, 0x41, key_lparam(0x1E)), out));
    GLINTFX_CHECK_EQ(out, 0);
    input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(input.step().key_presses(gltfx_physical_key::letter_a), 1U);
}

GLINTFX_TEST(a_system_key_is_a_fact_and_still_reaches_defwindowproc) {
    // Alt+F4 must still close the window: the route records the key and returns false.
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    window_input input{sources_for(keys)};
    const win32_input_route route = input.route();

    LRESULT out = 1;
    GLINTFX_CHECK(
        !route.handle(route.context, message(WM_SYSKEYDOWN, VK_F4, key_lparam(0x3E)), out));
    input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(input.step().key_presses(gltfx_physical_key::f4), 1U);
}

GLINTFX_TEST(alt_alone_is_consumed_and_alt_space_is_not) {
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    window_input input{sources_for(keys)};
    const win32_input_route route = input.route();

    LRESULT out = 1;
    GLINTFX_CHECK(route.handle(route.context, message(WM_SYSCOMMAND, SC_KEYMENU, 0), out));
    out = 1;
    GLINTFX_CHECK(!route.handle(route.context, message(WM_SYSCOMMAND, SC_KEYMENU, ' '), out));
}

GLINTFX_TEST(a_focus_loss_without_a_gain_is_no_fact) {
    // WM_KILLFOCUS with no focus gained before it (the window never had the focus) is no fact.
    fake_keyboard keyboard{};
    const key_state_reader keys{&keyboard, &fake_is_down};
    window_input input{sources_for(keys)};
    const win32_input_route route = input.route();

    LRESULT out = 1;
    GLINTFX_CHECK(route.handle(route.context, message(WM_KILLFOCUS, 0, 0), out));
    input.close_step(gltfx_time_point{});
    for (const auto &event : input.step().events()) {
        GLINTFX_CHECK(event.kind != glintfx::gltfx_input_event_kind::focus_lost);
    }
}

#endif // defined(_WIN32)
