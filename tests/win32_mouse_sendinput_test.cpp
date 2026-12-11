// SPDX-License-Identifier: AGPL-3.0-or-later
#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <chrono>
#include <cstddef>
#include <cstdio>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_event.hpp"
#include "platform/input/input_slot.hpp"
#include "platform/input/physical_key.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_input.hpp"

// win32_mouse_sendinput_test.cpp - WIN-INPUT commit 10, the mouse path driven by real SendInput.
// Only the Windows CI runs it (RUN_SERIAL): focus, keyboard and mouse are one thing on the
// runner, and a local run on the leader's machine is never claimed (order section 3, rule 7).
//
// The rules of order section 3, as they are enforced here:
//   1. the mouse is identified by the system's own events (SendInput), never by a fake message;
//   2. each window is shown, one of them is asked for the foreground, and the test waits for
//      the focus (GetFocus) before a key is injected; a click is the one case that starts
//      without focus, on purpose;
//   3. the pointer is placed inside the client area of the window that receives the event
//      (SetCursorPos), before every click or wheel step;
//   4. whatever button or key this file presses is released in the destructor, pass or fail;
//   5. RUN_SERIAL in tests/CMakeLists.txt;
//   6. without the focus inside the deadline, the test fails and writes the cause to stderr;
//   7. it runs only on the CI executor.
//
// SendInput returns before the message reaches the queue, so no test sleeps for a fixed time:
// after each press or release the test pumps the queue and waits for the live state to show it
// (button_is_down). A wheel step has no live state, so it is followed by a keyboard sentinel: the
// queue is in order, so the sentinel's arrival means the wheel was already handled.

namespace {

using glintfx::gltfx_input_event_kind;
using glintfx::gltfx_mouse_button;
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

// The real system sources, wrapped with the noexcept signatures window_input expects.
UINT system_map(UINT code, UINT map_type) noexcept { return ::MapVirtualKeyW(code, map_type); }

bool next_message(HWND hwnd, MSG &out) noexcept {
    return ::PeekMessageW(&out, hwnd, 0, 0, PM_NOREMOVE) != FALSE;
}

LONG message_time() noexcept { return ::GetMessageTime(); }

// The last mouse messages the queue carried, so a timeout can print what the window really got.
struct seen_message {
    UINT msg = 0;
    WPARAM wparam = 0;
    LPARAM lparam = 0;
};
std::array<seen_message, 16> g_seen{};
std::size_t g_seen_count = 0;

bool is_recorded(UINT msg) noexcept {
    return msg == WM_MOUSEACTIVATE || msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP ||
           msg == WM_MOUSEWHEEL || msg == WM_MOUSEHWHEEL;
}

// Dispatches every queued message, so the window procedure routes the mouse to window_input.
void pump_messages() noexcept {
    MSG msg{};
    while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE) != FALSE) {
        if (is_recorded(msg.message)) {
            g_seen[g_seen_count % g_seen.size()] =
                seen_message{msg.message, msg.wParam, msg.lParam};
            ++g_seen_count;
        }
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
}

// Prints the cause of a failed step on stderr: where the pointer is, which window is under it
// (class and title), who has the focus and the mouse messages the queue carried.
void report_pointer_cause(const char *what) noexcept {
    std::fprintf(stderr, "%s\n", what);
    POINT cursor{};
    static_cast<void>(::GetCursorPos(&cursor));
    std::fprintf(stderr, "  GetCursorPos=(%ld,%ld)\n", static_cast<long>(cursor.x),
                 static_cast<long>(cursor.y));
    HWND under = ::WindowFromPoint(cursor);
    wchar_t cls[64]{};
    wchar_t title[128]{};
    if (under != nullptr) {
        static_cast<void>(::GetClassNameW(under, cls, 64));
        static_cast<void>(::GetWindowTextW(under, title, 128));
    }
    std::fprintf(stderr, "  WindowFromPoint=%p class=%ls title=%ls\n", static_cast<void *>(under),
                 cls, title);
    std::fprintf(stderr, "  GetForegroundWindow=%p GetFocus=%p\n",
                 static_cast<void *>(::GetForegroundWindow()), static_cast<void *>(::GetFocus()));
    const std::size_t kept = g_seen_count < g_seen.size() ? g_seen_count : g_seen.size();
    for (std::size_t i = 0; i < kept; ++i) {
        const seen_message &seen = g_seen[(g_seen_count - kept + i) % g_seen.size()];
        std::fprintf(stderr, "  received msg=0x%04X wParam=0x%llX lParam=0x%llX\n", seen.msg,
                     static_cast<unsigned long long>(seen.wparam),
                     static_cast<unsigned long long>(seen.lparam));
    }
    if (kept == 0) {
        std::fprintf(stderr, "  no mouse message reached the queue\n");
    }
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
    report_pointer_cause(cause);
    return false;
}

// One mouse event from the system: a button change or a wheel step, with no position of its own
// (the pointer is placed first with place_pointer).
bool send_mouse(DWORD flags, DWORD data) noexcept {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flags;
    input.mi.mouseData = data;
    return ::SendInput(1, &input, sizeof(INPUT)) == 1;
}

// One key by scan code, the sentinel's key only; it is released by the destructor if a test fails.
bool send_key(WORD scan, bool release) noexcept {
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wScan = scan;
    input.ki.dwFlags = KEYEVENTF_SCANCODE;
    if (release) {
        input.ki.dwFlags |= KEYEVENTF_KEYUP;
    }
    return ::SendInput(1, &input, sizeof(INPUT)) == 1;
}

// Rule 3: the pointer goes to a point given in the client pixels of the window that gets the event.
// The position is read back: a pointer that did not go where it was asked makes the test refuse
// here, with the cause, instead of failing later as a click that never arrived.
bool place_pointer(HWND hwnd, LONG x, LONG y) {
    POINT point{x, y};
    if (::ClientToScreen(hwnd, &point) == FALSE) {
        return false;
    }
    if (::SetCursorPos(point.x, point.y) == FALSE) {
        return false;
    }
    POINT now{};
    if (::GetCursorPos(&now) == FALSE || now.x != point.x || now.y != point.y) {
        std::fprintf(stderr,
                     "win32_mouse_sendinput_test: SetCursorPos asked (%ld,%ld) and the "
                     "pointer is at (%ld,%ld); the test is refused\n",
                     static_cast<long>(point.x), static_cast<long>(point.y),
                     static_cast<long>(now.x), static_cast<long>(now.y));
        return false;
    }
    // The pointer is where it was asked, but another window may still be over it (the runner has
    // others). The click goes to the window under the pointer, so wait for it to be ours, by
    // event and not by time; the cause is reported on the timeout.
    return wait_until(
        [&] { return ::WindowFromPoint(point) == hwnd; },
        "win32_mouse_sendinput_test: the window under the pointer is not the one that gets the "
        "event within 5 s (another window stays over it)");
}

// The two windows, the route and the live step.
struct fixture {
    fixture() {
        win32_window_desc desc{};
        desc.logical_width = 320;
        desc.logical_height = 240;
        desc.title = "glintfx win32_mouse_sendinput_test";
        ready = display.open().has_value() && window.open(display, desc).has_value();
        desc.title = "glintfx win32_mouse_sendinput_test other";
        ready = ready && other.open(display, desc).has_value();
        if (ready) {
            // The two windows must not overlap, so a click reaches the one it is aimed at.
            static_cast<void>(::SetWindowPos(other.native_handle(), nullptr, 0, 0, 0, 0,
                                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE));
            static_cast<void>(::SetWindowPos(window.native_handle(), nullptr, 480, 0, 0, 0,
                                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE));
            window.set_input_route(input.route());
        }
    }

    // Rule 4: whatever this file pressed is released here, pass or fail.
    ~fixture() {
        static_cast<void>(send_mouse(MOUSEEVENTF_LEFTUP, 0));
        static_cast<void>(send_key(0x30, true));
        pump_messages();
        other.close();
        window.close();
        display.close();
    }

    fixture(const fixture &) = delete;
    fixture &operator=(const fixture &) = delete;
    fixture(fixture &&) = delete;
    fixture &operator=(fixture &&) = delete;

    // Shown, but not asked for the foreground: the window is inactive when the click arrives.
    // The window that gets the mouse is put topmost, so another window of the runner cannot stay
    // over it; SWP_NOACTIVATE keeps the focus where the test puts it.
    bool show_inactive(win32_window_adapter &target) {
        static_cast<void>(::ShowWindow(target.native_handle(), SW_SHOWNOACTIVATE));
        static_cast<void>(::SetWindowPos(target.native_handle(), HWND_TOPMOST, 0, 0, 0, 0,
                                         SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE));
        return target.native_handle() != nullptr;
    }

    // Rule 2 and rule 6: show, ask for the foreground, and wait for the focus up to the deadline.
    bool focus(win32_window_adapter &target) {
        static_cast<void>(::ShowWindow(target.native_handle(), SW_SHOW));
        static_cast<void>(::SetForegroundWindow(target.native_handle()));
        return wait_until(
            [&] { return ::GetFocus() == target.native_handle(); },
            "win32_mouse_sendinput_test: the focus did not arrive within 5 s "
            "(SetForegroundWindow was refused or WM_SETFOCUS never came); the test is refused");
    }

    // A button press that must reach the live step as down.
    bool press_left() {
        if (!send_mouse(MOUSEEVENTF_LEFTDOWN, 0)) {
            static_cast<void>(
                std::fputs("win32_mouse_sendinput_test: SendInput refused a press\n", stderr));
            return false;
        }
        return wait_until(
            [&] { return input.step().button_is_down(gltfx_mouse_button::left); },
            "win32_mouse_sendinput_test: the press did not reach the window within 5 s");
    }

    // A button release that must reach the live step as up.
    bool release_left() {
        if (!send_mouse(MOUSEEVENTF_LEFTUP, 0)) {
            static_cast<void>(
                std::fputs("win32_mouse_sendinput_test: SendInput refused a release\n", stderr));
            return false;
        }
        return wait_until(
            [&] { return !input.step().button_is_down(gltfx_mouse_button::left); },
            "win32_mouse_sendinput_test: the release did not reach the window within 5 s");
    }

    // The sentinel: a press and a release of a key nobody else uses. Once it arrives, every
    // message sent before it has been handled, so the wheel step can be read after it.
    bool sentinel() {
        if (!send_key(0x30, false)) {
            return false;
        }
        if (!wait_until(
                [&] { return input.step().is_held_now(key_slot{gltfx_physical_key::letter_b, 0}); },
                "win32_mouse_sendinput_test: the sentinel did not reach the window within 5 s")) {
            return false;
        }
        if (!send_key(0x30, true)) {
            return false;
        }
        return wait_until(
            [&] { return !input.step().is_held_now(key_slot{gltfx_physical_key::letter_b, 0}); },
            "win32_mouse_sendinput_test: the sentinel release did not reach the window within 5 s");
    }

    bool ready = false;
    win32_display_adapter display;
    win32_window_adapter window;
    win32_window_adapter other;
    key_state_reader reader = system_key_state_reader();
    window_input input{keyboard_sources{reader, &system_map, &next_message, &message_time}};
};

// A click, or a wheel step, of the window that was given the focus or the pointer. Rule 3 is
// applied here: the pointer is placed inside the window before the event is sent.
bool wheel_over_focused_window(fixture &f, DWORD delta) {
    if (!f.show_inactive(f.window) || !f.focus(f.window)) {
        return false;
    }
    if (!place_pointer(f.window.native_handle(), 10, 10)) {
        return false;
    }
    if (!send_mouse(MOUSEEVENTF_WHEEL, delta)) {
        return false;
    }
    return f.sentinel();
}

bool button_event_listed(const window_input &input, gltfx_input_event_kind kind,
                         gltfx_mouse_button button) {
    for (const auto &event : input.step().events()) {
        if (event.kind == kind && event.mouse_button == button) {
            return true;
        }
    }
    return false;
}

std::size_t wheel_event_count(const window_input &input) {
    std::size_t count = 0;
    for (const auto &event : input.step().events()) {
        if (event.kind == gltfx_input_event_kind::wheel_scrolled) {
            ++count;
        }
    }
    return count;
}

bool wheel_away_listed(const window_input &input) {
    for (const auto &event : input.step().events()) {
        if (event.kind == gltfx_input_event_kind::wheel_scrolled && event.wheel_notches.y > 0.0F) {
            return true;
        }
    }
    return false;
}

GLINTFX_TEST(a_click_without_focus_is_listed) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.show_inactive(f.window) || !f.focus(f.other)) {
        GLINTFX_CHECK(false);
        return;
    }
    if (!place_pointer(f.window.native_handle(), 10, 10)) {
        GLINTFX_CHECK(false);
        return;
    }
    GLINTFX_CHECK(f.press_left());
    GLINTFX_CHECK(f.release_left());
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK(button_event_listed(f.input, gltfx_input_event_kind::mouse_button_pressed,
                                      gltfx_mouse_button::left));
    GLINTFX_CHECK(button_event_listed(f.input, gltfx_input_event_kind::mouse_button_released,
                                      gltfx_mouse_button::left));
}

GLINTFX_TEST(the_wheel_with_focus_and_the_mouse_over_the_window_is_listed) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    GLINTFX_CHECK(wheel_over_focused_window(f, static_cast<DWORD>(WHEEL_DELTA)));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK_EQ(wheel_event_count(f.input), 1U);
}

GLINTFX_TEST(wheel_away_from_the_user_is_positive) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    GLINTFX_CHECK(wheel_over_focused_window(f, static_cast<DWORD>(WHEEL_DELTA)));
    f.input.close_step(gltfx_time_point{});
    GLINTFX_CHECK(wheel_away_listed(f.input));
}

} // namespace

#endif // defined(_WIN32)
