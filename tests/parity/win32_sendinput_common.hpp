// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

// win32_sendinput_common.hpp - what the Windows SendInput tests share: the deadline, the pump of
// the queue, the wait that fails with a cause, and one SendInput per key or mouse event. Used by
// input_driver_win32.cpp. The S tests of WIN-INPUT (win32_keyboard_sendinput_test.cpp,
// win32_mouse_sendinput_test.cpp) keep their own copies of these helpers until the swap is a
// commit of its own on w9c-win-input.
//
// Only the Windows build includes it. Only the Windows CI runs what uses it (RUN_SERIAL, order
// section 3 rules 5 and 7): focus, keyboard and mouse are one thing on the runner.

#include <chrono>
#include <cstddef>
#include <cstdio>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace glintfx::parity::win32_input {

using clock_type = std::chrono::steady_clock;
inline constexpr auto k_deadline = std::chrono::seconds(5);

// How many WM_MOUSEMOVE the pump has taken from the queue in this process. A failing check reports
// the difference, so a timeout shows whether the system delivered moves at all.
inline std::size_t g_mouse_move_count = 0;

// Dispatches every queued message, so the window procedure routes the events to window_input.
inline void pump_messages() noexcept {
    MSG msg{};
    while (::PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE) != FALSE) {
        if (msg.message == WM_MOUSEMOVE) {
            ++g_mouse_move_count;
        }
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
}

// Pumps the queue until done() holds, up to the deadline. On timeout the cause goes to stderr and
// false is returned: the caller fails with it. It waits on the queue, never on a fixed sleep.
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
    static_cast<void>(std::fputs(cause, stderr));
    static_cast<void>(std::fputs("\n", stderr));
    return false;
}

// One key event by scan code, identified as order section 3 rule 1 asks.
inline bool send_key(WORD scan, bool extended, bool release) noexcept {
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wScan = scan;
    input.ki.dwFlags |= KEYEVENTF_SCANCODE;
    if (extended) {
        input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    }
    if (release) {
        input.ki.dwFlags |= KEYEVENTF_KEYUP;
    }
    return ::SendInput(1, &input, sizeof(INPUT)) == 1;
}

// The press and the release of one key in ONE SendInput call, so the system queues both at once
// (the short tap of the input contract). Returns true when both were queued.
inline bool send_key_tap(WORD scan, bool extended) noexcept {
    INPUT events[2]{};
    for (INPUT &input : events) {
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = scan;
        input.ki.dwFlags = KEYEVENTF_SCANCODE;
        if (extended) {
            input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
        }
    }
    events[1].ki.dwFlags |= KEYEVENTF_KEYUP;
    return ::SendInput(2, events, sizeof(INPUT)) == 2;
}

// One mouse event: flags and data as the system defines them, with a relative move of dx, dy
// (zero for a button or a wheel step).
inline bool send_mouse(DWORD flags, DWORD data, LONG dx = 0, LONG dy = 0) noexcept {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flags;
    input.mi.mouseData = data;
    input.mi.dx = dx;
    input.mi.dy = dy;
    return ::SendInput(1, &input, sizeof(INPUT)) == 1;
}

// Puts the pointer at (x, y) of the window's client area. SetCursorPos places it; SendInput then
// sends the buttons and wheel steps from there (order section 3, rule 3).
inline bool place_pointer(HWND hwnd, LONG x, LONG y) noexcept {
    POINT point{x, y};
    if (::ClientToScreen(hwnd, &point) == FALSE) {
        return false;
    }
    return ::SetCursorPos(point.x, point.y) != FALSE;
}

} // namespace glintfx::parity::win32_input
