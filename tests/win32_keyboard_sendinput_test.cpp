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
#include <chrono>
#include <cstddef>
#include <cstdio>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_slot.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_input.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// win32_keyboard_sendinput_test.cpp - WIN-INPUT, the keyboard path driven by real SendInput.
// Only the Windows CI runs it (RUN_SERIAL): focus, keyboard and mouse are one thing on the
// runner, and a local run on the leader's machine is never claimed (order section 3, rule 7).
//
// The seven rules of order section 3, as they are enforced here:
//   1. identity by KEYEVENTF_SCANCODE, with KEYEVENTF_EXTENDEDKEY for extended keys; a virtual
//      key is sent only in the test of scan code 0 (the arrow test at the end);
//   2. the window is born hidden: it is shown with ShowWindow, asked for the foreground with
//      SetForegroundWindow, and the test waits for WM_SETFOCUS before injecting anything;
//   3. no mouse is clicked or scrolled here, so no mouse position is needed;
//   4. every key sent is released when the fixture leaves, also when a test fails;
//   5. RUN_SERIAL in tests/CMakeLists.txt;
//   6. without the focus inside the deadline the test fails, and writes the cause to stderr;
//   7. it runs only on the CI executor.
//
// SendInput returns before the message reaches the queue, so no test sleeps for a fixed time:
// after every injection the test pumps the queue and waits for the effect to show in the live
// step (is_held_now). To prove that something does NOT happen, a sentinel key is sent after it
// and the test waits for the sentinel: the queue is in order, so the sentinel's arrival means
// the earlier messages were already handled.

namespace {

using glintfx::gltfx_input_event_kind;
using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::key_slot;
using glintfx::platform::key_state_reader;
using glintfx::platform::keyboard_sources;
using glintfx::platform::system_key_state_reader;
using glintfx::platform::win32_display_adapter;
using glintfx::platform::win32_window_adapter;
using glintfx::platform::win32_window_desc;
using glintfx::platform::window_input;

using clock_type = std::chrono::steady_clock;
constexpr auto k_deadline = std::chrono::seconds(5);

// One key as the system sees it: the scan code and the extended bit, or a virtual key when the
// scan code is zero (only that one test does this).
struct key_spec {
    WORD scan;
    bool extended{};
    WORD virtual_key;
    gltfx_physical_key key{};
};

constexpr key_spec k_letter_a{0x1E, false, 'A', gltfx_physical_key::letter_a};
constexpr key_spec k_letter_b{0x30, false, 'B', gltfx_physical_key::letter_b};
constexpr key_spec k_enter{0x1C, false, VK_RETURN, gltfx_physical_key::enter_key};
constexpr key_spec k_keypad_enter{0x1C, true, VK_RETURN, gltfx_physical_key::keypad_enter};
constexpr key_spec k_left_shift{0x2A, false, VK_LSHIFT, gltfx_physical_key::left_shift};
constexpr key_spec k_right_shift{0x36, false, VK_RSHIFT, gltfx_physical_key::right_shift};
constexpr key_spec k_arrow_left{0x4B, true, VK_LEFT, gltfx_physical_key::arrow_left};
// Scan code zero: the system takes the key from the virtual key, and the product must say arrow.
// The map of Windows 11 may give the scan without the E0 prefix; the product takes the navigation
// keys as extended on the zero-scan path (key_message.cpp, is_navigation_key).
constexpr key_spec k_arrow_left_by_virtual_key{0, false, VK_LEFT, gltfx_physical_key::arrow_left};

// The real system sources, wrapped with the noexcept signatures window_input expects.
UINT system_map(UINT code, UINT map_type) noexcept { return ::MapVirtualKeyW(code, map_type); }

bool next_message(HWND hwnd, MSG &out) noexcept {
    return ::PeekMessageW(&out, hwnd, 0, 0, PM_NOREMOVE) != FALSE;
}

LONG message_time() noexcept { return ::GetMessageTime(); }

// The last key messages the queue carried, so a timeout can print what the window really got.
struct seen_key {
    UINT msg = 0;
    WPARAM wparam = 0;
    LPARAM lparam = 0;
};
std::array<seen_key, 16> g_seen_keys{};
std::size_t g_seen_key_count = 0;

// Dispatches every queued message, so the window procedure routes the keys to window_input.
void pump_messages() noexcept {
    MSG msg{};
    while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE) != FALSE) {
        if (msg.message == WM_KEYDOWN || msg.message == WM_KEYUP || msg.message == WM_SYSKEYDOWN ||
            msg.message == WM_SYSKEYUP) {
            const std::size_t slot = g_seen_key_count % g_seen_keys.size();
            g_seen_keys[slot] = seen_key{msg.message, msg.wParam, msg.lParam};
            ++g_seen_key_count;
        }
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
}

// The cause of a timeout, on stderr: who has the focus and the keys the window received.
void report_key_cause(const char *what) noexcept {
    (void)std::fprintf(stderr, "%s\n", what);
    (void)std::fprintf(stderr, "  GetForegroundWindow=%p GetFocus=%p\n",
                       static_cast<void *>(::GetForegroundWindow()),
                       static_cast<void *>(::GetFocus()));
    (void)std::fprintf(stderr, "  MapVirtualKeyW(VK_LEFT, MAPVK_VK_TO_VSC_EX)=0x%04X\n",
                       static_cast<unsigned int>(system_map(VK_LEFT, MAPVK_VK_TO_VSC_EX)));
    const std::size_t kept =
        g_seen_key_count < g_seen_keys.size() ? g_seen_key_count : g_seen_keys.size();
    for (std::size_t i = 0; i < kept; ++i) {
        const seen_key &key = g_seen_keys[(g_seen_key_count - kept + i) % g_seen_keys.size()];
        (void)std::fprintf(stderr, "  received msg=0x%04X wParam=0x%llX lParam=0x%llX\n", key.msg,
                           static_cast<unsigned long long>(key.wparam),
                           static_cast<unsigned long long>(key.lparam));
    }
    if (kept == 0) {
        (void)std::fprintf(stderr, "  no key message reached the queue\n");
    }
}

// Injects one key event with SendInput. Returns false when the system refused the event.
bool inject(const key_spec &spec, bool release) noexcept {
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    if (spec.scan == 0) {
        input.ki.wVk = spec.virtual_key;
    } else {
        input.ki.wScan = spec.scan;
        input.ki.dwFlags |= KEYEVENTF_SCANCODE;
    }
    if (spec.extended) {
        input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    }
    if (release) {
        input.ki.dwFlags |= KEYEVENTF_KEYUP;
    }
    return ::SendInput(1, &input, sizeof(INPUT)) == 1;
}

// Pumps the queue until done() holds, up to the deadline. On timeout the cause goes to stderr
// and false is returned. It waits on the queue itself, never on a fixed sleep.
template <typename Predicate> bool wait_until(Predicate done, const char *cause) {
    const auto deadline = clock_type::now() + k_deadline;
    for (;;) {
        pump_messages();
        if (done()) {
            return true;
        }
        if (clock_type::now() >= deadline) {
            break;
        }
        static_cast<void>(::MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT));
    }
    report_key_cause(cause);
    return false;
}

// The window, another window that takes the focus away, the route and the live step.
struct fixture {
    fixture() {
        win32_window_desc desc{};
        desc.logical_width = 320;
        desc.logical_height = 240;
        desc.title = "glintfx win32_keyboard_sendinput_test";
        ready = display.open().has_value() && window.open(display, desc).has_value();
        desc.title = "glintfx win32_keyboard_sendinput_test other";
        ready = ready && other.open(display, desc).has_value();
        if (ready) {
            window.set_input_route(input.route());
        }
    }

    // Rule 4: whatever was sent is released here, pass or fail.
    ~fixture() {
        for (std::size_t i = 0; i < sent_count; ++i) {
            static_cast<void>(inject(sent[i], true));
        }
        pump_messages();
        other.close();
        window.close();
        display.close();
    }

    fixture(const fixture &) = delete;
    fixture &operator=(const fixture &) = delete;
    fixture(fixture &&) = delete;
    fixture &operator=(fixture &&) = delete;

    // Rule 2 and rule 6: show, ask for the foreground, and wait for the focus up to the deadline.
    bool focus(win32_window_adapter &target) {
        ::ShowWindow(target.native_handle(), SW_SHOW);
        ::SetForegroundWindow(target.native_handle());
        return wait_until(
            [&] { return ::GetFocus() == target.native_handle(); },
            "win32_keyboard_sendinput_test: the focus did not arrive within 5 s "
            "(SetForegroundWindow was refused or WM_SETFOCUS never came); the test is refused");
    }

    bool send(const key_spec &spec, bool release) {
        if (!release && sent_count < sent.size()) {
            sent[sent_count++] = spec;
        }
        return inject(spec, release);
    }

    // A press that must reach the live step as held.
    bool down(const key_spec &spec) {
        if (!send(spec, false)) {
            static_cast<void>(
                std::fputs("win32_keyboard_sendinput_test: SendInput refused a press\n", stderr));
            return false;
        }
        return wait_until(
            [&] { return input.step().is_held_now(key_slot{spec.key, 0}); },
            "win32_keyboard_sendinput_test: the press did not reach the window within 5 s");
    }

    // A release that must reach the live step as not held.
    bool up(const key_spec &spec) {
        if (!send(spec, true)) {
            static_cast<void>(
                std::fputs("win32_keyboard_sendinput_test: SendInput refused a release\n", stderr));
            return false;
        }
        return wait_until(
            [&] { return !input.step().is_held_now(key_slot{spec.key, 0}); },
            "win32_keyboard_sendinput_test: the release did not reach the window within 5 s");
    }

    // The sentinel: a press and a release of a key nobody else uses. Once it arrives, every
    // message sent before it has been handled, so "nothing happened" can be asserted.
    bool sentinel() { return down(k_letter_b) && up(k_letter_b); }

    bool ready = false;
    win32_display_adapter display;
    win32_window_adapter window;
    win32_window_adapter other;
    key_state_reader reader = system_key_state_reader();
    window_input input{keyboard_sources{reader, &system_map, &next_message, &message_time}};
    std::array<key_spec, 8> sent{};
    std::size_t sent_count = 0;
};

bool event_listed(const window_input &input, gltfx_input_event_kind kind, gltfx_physical_key key) {
    for (const auto &event : input.step().events()) {
        if (event.kind == kind && event.physical_key == key) {
            return true;
        }
    }
    return false;
}

bool canceled_release_listed(const window_input &input, gltfx_physical_key key) {
    for (const auto &event : input.step().events()) {
        if (event.kind == gltfx_input_event_kind::key_released && event.physical_key == key &&
            event.canceled) {
            return true;
        }
    }
    return false;
}

} // namespace

GLINTFX_TEST(a_key_pressed_by_the_system_is_listed_and_down) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.window)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.down(k_letter_a));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK(
        event_listed(f.input, gltfx_input_event_kind::key_pressed, gltfx_physical_key::letter_a));
    GLINTFX_CHECK(f.input.step().key_is_down(gltfx_physical_key::letter_a));
    GLINTFX_CHECK(f.up(k_letter_a));
}

GLINTFX_TEST(losing_the_focus_to_another_window_cancels_the_held_key) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.window) || !f.down(k_letter_a)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.focus(f.other));
    // The loss cancels the held key: it stops being held with no release from the user.
    GLINTFX_CHECK(wait_until(
        [&] { return !f.input.step().is_held_now(key_slot{gltfx_physical_key::letter_a, 0}); },
        "win32_keyboard_sendinput_test: the focus loss did not cancel the held key within 5 s"));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK(!f.input.step().has_focus());
    GLINTFX_CHECK(canceled_release_listed(f.input, gltfx_physical_key::letter_a));
}

GLINTFX_TEST(a_key_held_across_a_focus_change_is_ignored_until_released) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.other)) {
        GLINTFX_CHECK(false);
        return;
    }
    // Pressed while the other window has the focus; the key is down when our window gains it.
    GLINTFX_CHECK(f.send(k_letter_a, false));
    GLINTFX_CHECK(
        wait_until([&] { return f.reader.is_down('A'); },
                   "win32_keyboard_sendinput_test: the system never saw the key down within 5 s"));
    GLINTFX_CHECK(f.focus(f.window));
    GLINTFX_CHECK(f.sentinel());
    // The key was down at the gain: it is ignored, so the sentinel's arrival proves it is not held.
    GLINTFX_CHECK(!f.input.step().is_held_now(key_slot{gltfx_physical_key::letter_a, 0}));
    // The user lets go; the sentinel after the release proves the release was handled too.
    GLINTFX_CHECK(f.up(k_letter_a));
    GLINTFX_CHECK(f.sentinel());
    // Only now a new press is delivered.
    GLINTFX_CHECK(f.down(k_letter_a));
    GLINTFX_CHECK(f.up(k_letter_a));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::letter_a), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_releases(gltfx_physical_key::letter_a), 1U);
}

GLINTFX_TEST(the_repeat_bit_is_a_repeat_request_and_never_a_press) {
    // A second key-down with no release between is never a second press, whether or not the
    // system marks it with the repeat bit: the sentinel proves the second message was handled.
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.window) || !f.down(k_letter_a)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.send(k_letter_a, false));
    GLINTFX_CHECK(f.sentinel());
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::letter_a), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_releases(gltfx_physical_key::letter_a), 0U);
    GLINTFX_CHECK(f.up(k_letter_a));
}

GLINTFX_TEST(an_extended_arrow_sent_by_sendinput_is_the_arrow_and_not_the_keypad) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.window)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.down(k_arrow_left));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::arrow_left), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::keypad_4), 0U);
    GLINTFX_CHECK(f.up(k_arrow_left));
}

GLINTFX_TEST(an_arrow_with_a_zero_scan_code_is_the_arrow_and_not_the_keypad) {
    // Rule 1: the one test that sends a virtual key. Scan code zero makes the system translate it.
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.window)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.down(k_arrow_left_by_virtual_key));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::arrow_left), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::keypad_4), 0U);
    GLINTFX_CHECK(f.up(k_arrow_left_by_virtual_key));
}

GLINTFX_TEST(enter_and_keypad_enter_are_different_keys) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.window)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.down(k_enter));
    GLINTFX_CHECK(f.up(k_enter));
    GLINTFX_CHECK(f.down(k_keypad_enter));
    GLINTFX_CHECK(f.up(k_keypad_enter));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::enter_key), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::keypad_enter), 1U);
}

GLINTFX_TEST(left_and_right_shift_are_different_keys) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.focus(f.window)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.down(k_left_shift));
    GLINTFX_CHECK(f.up(k_left_shift));
    GLINTFX_CHECK(f.down(k_right_shift));
    GLINTFX_CHECK(f.up(k_right_shift));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::left_shift), 1U);
    GLINTFX_CHECK_EQ(f.input.step().key_presses(gltfx_physical_key::right_shift), 1U);
}

#endif // defined(_WIN32)
