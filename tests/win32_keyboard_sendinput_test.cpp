// SPDX-License-Identifier: AGPL-3.0-or-later
#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdio>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/physical_key.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_input.hpp"

// win32_keyboard_sendinput_test.cpp - WIN-INPUT, the keyboard path driven by real SendInput.
// Only the Windows CI runs it (RUN_SERIAL): focus, keyboard and mouse are one thing on the
// runner, and a local run on the leader's machine is never claimed (order section 3, rule 7).
//
// The seven rules of order section 3, as they are enforced here:
//   1. identity by KEYEVENTF_SCANCODE, with KEYEVENTF_EXTENDEDKEY for extended keys; a virtual
//      key is sent only in the test of scan code 0 (the last test below);
//   2. the window is born hidden: it is shown with ShowWindow, asked for the foreground with
//      SetForegroundWindow, and the test waits for WM_SETFOCUS before injecting anything;
//   3. no mouse is clicked or scrolled here, so no mouse position is needed;
//   4. every key sent is released at the end by a guard, also when the test fails;
//   5. RUN_SERIAL in tests/CMakeLists.txt;
//   6. without the focus inside the deadline the test fails, and writes the cause to stderr;
//   7. it runs only on the CI executor.

namespace {

using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::platform::key_state_reader;
using glintfx::platform::keyboard_sources;
using glintfx::platform::system_key_state_reader;
using glintfx::platform::win32_display_adapter;
using glintfx::platform::win32_window_adapter;
using glintfx::platform::win32_window_desc;
using glintfx::platform::window_input;

constexpr auto k_focus_deadline = std::chrono::seconds(5);

// The real system sources, wrapped with the noexcept signatures window_input expects.
UINT system_map(UINT code, UINT map_type) noexcept { return ::MapVirtualKeyW(code, map_type); }

bool next_message(HWND hwnd, MSG &out) noexcept {
    return ::PeekMessageW(&out, hwnd, 0, 0, PM_NOREMOVE) != FALSE;
}

LONG message_time() noexcept { return ::GetMessageTime(); }

// Dispatches every queued message, so the window procedure routes the keys to window_input.
void pump_messages() noexcept {
    MSG msg{};
    while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE) != FALSE) {
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
}

// Rule 4: whatever was sent, it is released when the test leaves, pass or fail.
class release_on_exit {
  public:
    ~release_on_exit() {
        for (std::size_t i = 0; i < count; ++i) {
            send(keys[i], /*release=*/true);
        }
        pump_messages();
    }

    void track(WORD scan, bool extended, WORD virtual_key) noexcept {
        if (count < keys.size()) {
            keys[count++] = sent_key{scan, extended, virtual_key};
        }
    }

    struct sent_key {
        WORD scan = 0;
        bool extended = false;
        WORD virtual_key = 0;
    };

    static bool send(sent_key key, bool release) noexcept {
        INPUT input{};
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = key.scan;
        input.ki.dwFlags = 0;
        if (key.scan == 0) {
            input.ki.wVk = key.virtual_key;
        } else {
            input.ki.dwFlags |= KEYEVENTF_SCANCODE;
        }
        if (key.extended) {
            input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
        }
        if (release) {
            input.ki.dwFlags |= KEYEVENTF_KEYUP;
        }
        return ::SendInput(1, &input, sizeof(INPUT)) == 1;
    }

    std::array<sent_key, 4> keys{};
    std::size_t count = 0;
};

// Rule 2 and rule 6: show, ask for the foreground, and wait for WM_SETFOCUS up to a deadline.
// On failure the cause is written to stderr and false is returned; nothing is injected then.
bool wait_for_focus(win32_window_adapter &window, window_input &input) {
    ::ShowWindow(window.native_handle(), SW_SHOW);
    ::SetForegroundWindow(window.native_handle());
    const auto deadline = std::chrono::steady_clock::now() + k_focus_deadline;
    while (std::chrono::steady_clock::now() < deadline) {
        pump_messages();
        if (::GetForegroundWindow() == window.native_handle() &&
            ::GetFocus() == window.native_handle()) {
            input.attach(window.native_handle(), gltfx_time_point{});
            return true;
        }
    }
    static_cast<void>(std::fputs(
        "win32_keyboard_sendinput_test: the focus did not arrive within 5 s "
        "(SetForegroundWindow was refused or the window never got WM_SETFOCUS); the test is "
        "refused\n",
        stderr));
    return false;
}

struct fixture {
    win32_display_adapter display;
    win32_window_adapter window;
    key_state_reader reader = system_key_state_reader();
    window_input input{keyboard_sources{reader, &system_map, &next_message, &message_time}};
    bool ready = false;

    fixture() {
        win32_window_desc desc{};
        desc.logical_width = 320;
        desc.logical_height = 240;
        desc.title = "glintfx win32_keyboard_sendinput_test";
        ready = display.open().has_value() && window.open(display, desc).has_value();
        if (ready) {
            window.set_input_route(input.route());
        }
    }

    ~fixture() {
        window.close();
        display.close();
    }
};

} // namespace

GLINTFX_TEST(a_scan_code_letter_sent_by_sendinput_is_one_press_and_one_release) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !wait_for_focus(f.window, f.input)) {
        GLINTFX_CHECK(false);
        return;
    }

    release_on_exit guard;
    guard.track(0x1E, false, 0); // letter A, by its scan code
    GLINTFX_CHECK(release_on_exit::send({0x1E, false, 0}, /*release=*/false));
    pump_messages();
    GLINTFX_CHECK(release_on_exit::send({0x1E, false, 0}, /*release=*/true));
    pump_messages();

    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::letter_a), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_releases(gltfx_physical_key::letter_a), 1U);
}

GLINTFX_TEST(an_extended_arrow_sent_by_sendinput_is_the_arrow_and_not_the_keypad) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !wait_for_focus(f.window, f.input)) {
        GLINTFX_CHECK(false);
        return;
    }

    release_on_exit guard;
    guard.track(0x4B, true, 0); // left arrow: scan 0x4B with the extended bit
    GLINTFX_CHECK(release_on_exit::send({0x4B, true, 0}, /*release=*/false));
    pump_messages();
    GLINTFX_CHECK(release_on_exit::send({0x4B, true, 0}, /*release=*/true));
    pump_messages();

    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::arrow_left), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::keypad_4), 0U);
}

GLINTFX_TEST(a_virtual_key_with_scan_code_zero_is_the_arrow_and_not_the_keypad) {
    // Rule 1: the one test that sends a virtual key. Scan code 0 makes the system translate it.
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !wait_for_focus(f.window, f.input)) {
        GLINTFX_CHECK(false);
        return;
    }

    release_on_exit guard;
    guard.track(0, false, VK_LEFT);
    GLINTFX_CHECK(release_on_exit::send({0, false, VK_LEFT}, /*release=*/false));
    pump_messages();
    GLINTFX_CHECK(release_on_exit::send({0, false, VK_LEFT}, /*release=*/true));
    pump_messages();

    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::arrow_left), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::keypad_4), 0U);
}

#endif // defined(_WIN32)
