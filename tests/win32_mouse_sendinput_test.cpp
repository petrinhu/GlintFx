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
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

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
// each press, release or wheel step is awaited by its own event. On every turn the test pumps the
// queue, closes a step and looks for the event in the step it just closed. A button's state is
// read from that same closed step (button_is_down there), never from the live state of an earlier
// step, so a change the queue did not deliver cannot pass for one it did.

namespace {

using glintfx::gltfx_input_event_kind;
using glintfx::gltfx_mouse_button;
using glintfx::gltfx_time_point;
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

// The last WM_MOUSEMOVE the queue carried, with the window it was for and its client point. It is
// the proof that the system routes the pointer to the window the test placed it on (see
// wait_for_delivery).
struct mouse_move_seen {
    HWND hwnd = nullptr;
    LONG x = 0;
    LONG y = 0;
};
mouse_move_seen g_last_move{};

// How many WM_MOUSEMOVE the queue handed out in the current case, whatever the window, so a
// timeout can tell "no move arrived" from "moves arrived, none for this point".
std::size_t g_move_count = 0;

// The pointer requests and reads of the current case, in order, with GetTickCount64. A timeout
// prints them, so a missed move shows what was asked, what the system answered and when. A
// "before" sample is the position read by place_pointer's guard just before its first
// SetCursorPos: the point the pointer had when the placement started.
struct pointer_sample {
    bool requested = false;
    LONG x = 0;
    LONG y = 0;
    ULONGLONG tick = 0;
    bool before = false;
};
std::array<pointer_sample, 32> g_trace{};
std::size_t g_trace_count = 0;

// The last SetCursorPos of the case: the screen point asked, what the call returned and, only when
// the call returned FALSE, GetLastError right after it. It separates "the call was refused" from
// "the call was accepted and the position never came back" in a timeout.
struct set_cursor_record {
    bool valid = false;
    POINT asked{};
    BOOL returned = FALSE;
    DWORD last_error = 0;
};
set_cursor_record g_last_set{};

// The client point read by place_pointer's guard before the first SetCursorPos of the current
// placement, kept apart from the ring so that a timeout always prints it, however many reads the
// wait added after it. valid is false until a placement reads the pointer in this case.
struct pre_request_record {
    bool valid = false;
    LONG x = 0;
    LONG y = 0;
    ULONGLONG tick = 0;
};
pre_request_record g_before{};

// Queued messages the pump took in the current case, counted by type. PeekMessage returns posted
// and queued messages only; messages the system sends straight to the window procedure (for
// example WM_SETFOCUS or WM_SETCURSOR) never reach this count, and the report says so.
constexpr std::array<UINT, 6> k_counted_types = {WM_MOUSEMOVE, WM_NCMOUSEMOVE, WM_LBUTTONDOWN,
                                                 WM_LBUTTONUP, WM_MOUSEWHEEL,  WM_MOUSEHWHEEL};
std::array<std::size_t, 6> g_type_count{};
std::size_t g_other_count = 0;

// Diagnostic state of a low-level mouse hook (WH_MOUSE_LL), installed by each fixture and only read
// on a failure. The hook sees the input the system generates, before any thread queue: its count
// against the WM_MOUSEMOVE the queue handed out separates "the system did not see the move" from
// "the system saw it and the queue did not get it" (hypothesis H3). It never changes the outcome.
struct low_level_state {
    HHOOK handle = nullptr;
    DWORD install_error = 0;
    std::size_t events = 0;
    std::size_t moves = 0;
    LONG last_x = 0;
    LONG last_y = 0;
};
low_level_state g_ll{};

// Runs on the thread that installed the hook, inside the message pump. It only counts and passes
// on.
LRESULT CALLBACK low_level_mouse_hook(int code, WPARAM wparam, LPARAM lparam) noexcept {
    if (code == HC_ACTION) {
        const auto *info = reinterpret_cast<const MSLLHOOKSTRUCT *>(lparam);
        ++g_ll.events;
        if (wparam == WM_MOUSEMOVE) {
            ++g_ll.moves;
            g_ll.last_x = info->pt.x;
            g_ll.last_y = info->pt.y;
        }
    }
    return ::CallNextHookEx(nullptr, code, wparam, lparam);
}

// The hook is off unless asked for: a low-level hook sits on the synchronous input path, so it can
// change the timing being measured. GLINTFX_WHEEL_HOOK=1 turns it on for a diagnostic run; the
// control case below installs it only under the same opt-in, and returns at once without it.
// How to run the diagnostic: set GLINTFX_WHEEL_HOOK=1 in the environment of a manual run of this
// test binary on Windows, and compare its "hook=1" timing line with a run without the variable.
// No CI job sets it: the gate measures the hook-off condition, and this opt-in stays outside it.
bool hook_requested() noexcept {
    wchar_t value[4]{};
    const DWORD length = ::GetEnvironmentVariableW(L"GLINTFX_WHEEL_HOOK", value, 4);
    return length == 1 && value[0] == L'1';
}

void pump_messages() noexcept;

// Pumps the queue until the hook has counted at least target moves, up to the deadline. It is a
// measurement of the control case, so it prints nothing on timeout; the caller reports the result.
bool pump_until_moves(std::size_t target) {
    const auto deadline = clock_type::now() + k_deadline;
    for (;;) {
        pump_messages();
        if (g_ll.moves >= target) {
            return true;
        }
        if (clock_type::now() >= deadline) {
            return false;
        }
        static_cast<void>(::MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT));
    }
}

// SetCursorPos requests of the current case that asked for the point the pointer already had
// (client point, read just before the call). The test avoids that in place_pointer; this counter
// measures whether any request of the case was of that kind (hypothesis H1).
std::size_t g_same_point_requests = 0;

// Ordinal of the fixture in this process: 1 is the first case that ran here. It is not reset, so a
// failure shows whether the case was the first, second or later one of the same process (H2).
std::size_t g_case_ordinal = 0;

// A read that repeats the last sample is not recorded: the wait polls every 10 ms, and the ring
// must keep the requests, not thousands of identical reads.
void trace_pointer(bool requested, LONG x, LONG y) noexcept {
    if (g_trace_count > 0) {
        const pointer_sample &last = g_trace[(g_trace_count - 1) % g_trace.size()];
        if (!requested && !last.requested && last.x == x && last.y == y) {
            return;
        }
    }
    g_trace[g_trace_count % g_trace.size()] = pointer_sample{requested, x, y, ::GetTickCount64()};
    ++g_trace_count;
}

// The position the guard of place_pointer reads before the first SetCursorPos of a placement. It
// is always recorded, never deduplicated: its own tick is the proof of when the pointer was seen
// there, even when the previous sample was a read at the same point.
void trace_pre_request(LONG x, LONG y) noexcept {
    g_trace[g_trace_count % g_trace.size()] = pointer_sample{false, x, y, ::GetTickCount64(), true};
    ++g_trace_count;
    g_before = pre_request_record{true, x, y, ::GetTickCount64()};
}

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
        bool counted = false;
        for (std::size_t i = 0; i < k_counted_types.size(); ++i) {
            if (msg.message == k_counted_types[i]) {
                ++g_type_count[i];
                counted = true;
            }
        }
        if (!counted) {
            ++g_other_count;
        }
        if (msg.message == WM_MOUSEMOVE) {
            ++g_move_count;
            g_last_move =
                mouse_move_seen{msg.hwnd, static_cast<LONG>(static_cast<short>(LOWORD(msg.lParam))),
                                static_cast<LONG>(static_cast<short>(HIWORD(msg.lParam)))};
        }
        ::TranslateMessage(&msg);
        ::DispatchMessageW(&msg);
    }
}

// Prints the cause of a failed step on stderr: where the pointer is, which window is under it
// (class and title), who has the focus and the mouse messages the queue carried.
void report_pointer_cause(const char *what) noexcept {
    (void)std::fprintf(stderr, "%s\n", what);
    POINT cursor{};
    static_cast<void>(::GetCursorPos(&cursor));
    // Before and after of the pointer: "before" is the client point place_pointer read before its
    // first SetCursorPos of the case (client coordinates); "at the failure" is GetCursorPos now
    // (screen coordinates). Both are printed with their unit and tick.
    if (g_before.valid) {
        (void)std::fprintf(stderr, "  before the placement (client)=(%ld,%ld) tick=%llu ms\n",
                           static_cast<long>(g_before.x), static_cast<long>(g_before.y),
                           static_cast<unsigned long long>(g_before.tick));
    } else {
        (void)std::fprintf(stderr, "  before the placement: no placement read in this case\n");
    }
    (void)std::fprintf(stderr, "  at the failure (screen)=(%ld,%ld) tick=%llu ms\n",
                       static_cast<long>(cursor.x), static_cast<long>(cursor.y),
                       static_cast<unsigned long long>(::GetTickCount64()));
    HWND under = ::WindowFromPoint(cursor);
    wchar_t cls[64]{};
    wchar_t title[128]{};
    if (under != nullptr) {
        static_cast<void>(::GetClassNameW(under, cls, 64));
        static_cast<void>(::GetWindowTextW(under, title, 128));
    }
    (void)std::fprintf(stderr, "  WindowFromPoint=%p class=%ls title=%ls\n",
                       static_cast<void *>(under), cls, title);
    (void)std::fprintf(stderr, "  GetForegroundWindow=%p GetFocus=%p\n",
                       static_cast<void *>(::GetForegroundWindow()),
                       static_cast<void *>(::GetFocus()));
    const std::size_t kept = g_seen_count < g_seen.size() ? g_seen_count : g_seen.size();
    for (std::size_t i = 0; i < kept; ++i) {
        const seen_message &seen = g_seen[(g_seen_count - kept + i) % g_seen.size()];
        (void)std::fprintf(stderr, "  received msg=0x%04X wParam=0x%llX lParam=0x%llX\n", seen.msg,
                           static_cast<unsigned long long>(seen.wparam),
                           static_cast<unsigned long long>(seen.lparam));
    }
    if (kept == 0) {
        (void)std::fprintf(stderr, "  the pump took no activation, button or wheel message "
                                   "(WM_MOUSEMOVE is counted on its own line below)\n");
    }
    (void)std::fprintf(stderr,
                       "  WM_MOUSEMOVE taken from the queue in this case: %zu; last hwnd=%p "
                       "x=%ld y=%ld\n",
                       g_move_count, static_cast<void *>(g_last_move.hwnd),
                       static_cast<long>(g_last_move.x), static_cast<long>(g_last_move.y));
    // Queued messages taken by the pump in this case, by type; the last line is every other type.
    for (std::size_t i = 0; i < k_counted_types.size(); ++i) {
        (void)std::fprintf(stderr, "  queued msg type 0x%04X taken by the pump: %zu\n",
                           static_cast<unsigned>(k_counted_types[i]), g_type_count[i]);
    }
    (void)std::fprintf(stderr, "  queued msg, other types taken by the pump: %zu\n", g_other_count);
    // Last input time of the whole system, read-only: SendInput updates it, so a value near zero
    // shows the injected input reached the system even when the window received nothing.
    LASTINPUTINFO last_input{};
    last_input.cbSize = sizeof(LASTINPUTINFO);
    ::SetLastError(0);
    const BOOL last_input_ok = ::GetLastInputInfo(&last_input);
    const DWORD last_input_error = ::GetLastError();
    const DWORD now32 = static_cast<DWORD>(::GetTickCount64());
    (void)std::fprintf(
        stderr,
        "  GetLastInputInfo returned=%d dwTime=%lu now=%lu ms_since_last_input=%lu "
        "GetLastError=%lu\n",
        static_cast<int>(last_input_ok), static_cast<unsigned long>(last_input.dwTime),
        static_cast<unsigned long>(now32), static_cast<unsigned long>(now32 - last_input.dwTime),
        static_cast<unsigned long>(last_input_error));
    const std::size_t trace_kept = g_trace_count < g_trace.size() ? g_trace_count : g_trace.size();
    for (std::size_t i = 0; i < trace_kept; ++i) {
        const pointer_sample &sample = g_trace[(g_trace_count - trace_kept + i) % g_trace.size()];
        const char *label = sample.before      ? "before   "
                            : sample.requested ? "requested"
                                               : "read     ";
        (void)std::fprintf(stderr, "  %s client=(%ld,%ld) tick=%llu ms\n", label,
                           static_cast<long>(sample.x), static_cast<long>(sample.y),
                           static_cast<unsigned long long>(sample.tick));
    }
    if (g_last_set.valid) {
        (void)std::fprintf(stderr, "  SetCursorPos asked=(%ld,%ld) returned=%d",
                           static_cast<long>(g_last_set.asked.x),
                           static_cast<long>(g_last_set.asked.y),
                           static_cast<int>(g_last_set.returned));
        if (g_last_set.returned == FALSE) {
            (void)std::fprintf(stderr, " GetLastError=%lu",
                               static_cast<unsigned long>(g_last_set.last_error));
        }
        (void)std::fprintf(stderr, "\n");
    }
    // Hypothesis lines (H1, H2, H3): counters already read, no call that touches the queue.
    (void)std::fprintf(stderr,
                       "  H1 SetCursorPos requests to the point the pointer already had, in this "
                       "case: %zu\n",
                       g_same_point_requests);
    (void)std::fprintf(stderr, "  H2 case ordinal in this process: %zu\n", g_case_ordinal);
    (void)std::fprintf(
        stderr,
        "  H3 low-level hook: installed=%d install GetLastError=%lu events=%zu "
        "WM_MOUSEMOVE seen by the hook=%zu last screen=(%ld,%ld); WM_MOUSEMOVE "
        "handed out by the queue=%zu\n",
        g_ll.handle != nullptr ? 1 : 0, static_cast<unsigned long>(g_ll.install_error), g_ll.events,
        g_ll.moves, static_cast<long>(g_ll.last_x), static_cast<long>(g_ll.last_y), g_move_count);
    // Read-only on this path, after the case has already failed: none of these calls alters what
    // the next step of the test does. GetQueueStatus is the one that clears its "since the last
    // call" bits, so it runs last.
    const DWORD queue = ::GetQueueStatus(QS_MOUSEMOVE | QS_MOUSEBUTTON);
    (void)std::fprintf(stderr,
                       "  GetQueueStatus(QS_MOUSEMOVE|QS_MOUSEBUTTON): in queue=0x%04lX "
                       "since last PeekMessage/GetQueueStatus=0x%04lX (zero does not prove the "
                       "message was not generated: the pump's own PeekMessage clears these bits "
                       "on every pass)\n",
                       static_cast<unsigned long>(HIWORD(queue)),
                       static_cast<unsigned long>(LOWORD(queue)));
    (void)std::fprintf(stderr, "  GetCapture (this thread)=%p\n",
                       static_cast<void *>(::GetCapture()));
    RECT clip{};
    ::SetLastError(0);
    const BOOL clip_ok = ::GetClipCursor(&clip);
    const DWORD clip_error = ::GetLastError();
    (void)std::fprintf(stderr,
                       "  GetClipCursor returned=%d clip=(%ld,%ld)-(%ld,%ld) GetLastError=%lu\n",
                       static_cast<int>(clip_ok), static_cast<long>(clip.left),
                       static_cast<long>(clip.top), static_cast<long>(clip.right),
                       static_cast<long>(clip.bottom), static_cast<unsigned long>(clip_error));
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

// What the closed step that carried the awaited event says: how many events of that kind it lists,
// whether the button is down in that same step, and whether a wheel step in it goes away from
// the user. The fields are read at the moment the event is found, never later.
struct step_outcome {
    std::size_t matching = 0;
    bool held = false;
    bool positive_notch = false;
};

// Waits on the event itself, not on a state: each turn pumps the queue, closes a step, and looks
// for the events the closed step lists. The first step that lists one ends the wait. On timeout
// the cause and the messages received go to stderr, and the outcome keeps matching at zero.
template <typename Matcher>
step_outcome wait_for_event(window_input &input, Matcher matches, gltfx_mouse_button button,
                            const char *cause) {
    const auto deadline = clock_type::now() + k_deadline;
    for (;;) {
        pump_messages();
        input.close_step(gltfx_time_point{});
        step_outcome outcome{};
        for (const auto &event : input.step().events()) {
            if (matches(event)) {
                ++outcome.matching;
                if (event.kind == gltfx_input_event_kind::wheel_scrolled &&
                    event.wheel_notches.y > 0.0F) {
                    outcome.positive_notch = true;
                }
            }
        }
        if (outcome.matching > 0) {
            outcome.held = input.step().button_is_down(button);
            return outcome;
        }
        if (clock_type::now() >= deadline) {
            break;
        }
        static_cast<void>(::MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT));
    }
    report_pointer_cause(cause);
    return step_outcome{};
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

// Moves the pointer to a client point of hwnd and reads it back. It is the single move of the
// file: place_pointer calls it twice, once away and once at the target.
bool set_pointer(HWND hwnd, LONG x, LONG y) {
    POINT point{x, y};
    if (::ClientToScreen(hwnd, &point) == FALSE) {
        return false;
    }
    trace_pointer(true, x, y);
    // H1: a read only, taken before the request, to count a request for the point already held.
    POINT held{};
    if (::GetCursorPos(&held) != FALSE && ::ScreenToClient(hwnd, &held) != FALSE && held.x == x &&
        held.y == y) {
        ++g_same_point_requests;
    }
    g_last_set = set_cursor_record{};
    g_last_set.valid = true;
    g_last_set.asked = point;
    g_last_set.returned = ::SetCursorPos(point.x, point.y);
    if (g_last_set.returned == FALSE) {
        g_last_set.last_error = ::GetLastError();
        return false;
    }
    // The read may come back before SetCursorPos is visible to the caller: a read right after the
    // move has returned the position of the previous placement (see the cause in the commit). So
    // the position is read again, pumping the queue between reads, until it matches or the
    // deadline passes. The comparison stays exact; only the moment of the read moves.
    POINT now{};
    const bool placed = wait_until(
        [&] {
            if (::GetCursorPos(&now) == FALSE) {
                return false;
            }
            POINT client = now;
            static_cast<void>(::ScreenToClient(hwnd, &client));
            trace_pointer(false, client.x, client.y);
            return now.x == point.x && now.y == point.y;
        },
        "win32_mouse_sendinput_test: GetCursorPos did not return the position SetCursorPos asked "
        "for");
    if (!placed) {
        (void)std::fprintf(stderr,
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

// Rule 3, applied to every placement of this file: the pointer first goes to a point far from the
// target, the window must receive the WM_MOUSEMOVE of that point, and only then it goes to the
// target, so that the move to the target is a real change of position. The reason is a hypothesis
// not verified: that SetCursorPos to the point the pointer already has produces no WM_MOUSEMOVE.
// The Microsoft documentation of SetCursorPos does not state it either way. The "before" line of
// the trace (trace_pre_request) is what will test that hypothesis. The far point is one of a few
// fixed client points, chosen so that it is neither the target nor the position the pointer
// already has. The wait is by event (the move of the far point), never by time.
bool wait_for_move_to(HWND hwnd, LONG x, LONG y) {
    return wait_until(
        [&] { return g_last_move.hwnd == hwnd && g_last_move.x == x && g_last_move.y == y; },
        "win32_mouse_sendinput_test: the move to the away point did not reach the window within "
        "5 s (no WM_MOUSEMOVE at that point)");
}

bool place_pointer(HWND hwnd, LONG x, LONG y) {
    constexpr LONG away_points[][2] = {{200, 160}, {280, 200}, {60, 200}};
    POINT cursor{};
    if (::GetCursorPos(&cursor) == FALSE || ::ScreenToClient(hwnd, &cursor) == FALSE) {
        return false;
    }
    trace_pre_request(cursor.x, cursor.y);
    for (const auto &away : away_points) {
        const bool is_target = away[0] == x && away[1] == y;
        const bool is_here = away[0] == cursor.x && away[1] == cursor.y;
        if (is_target || is_here) {
            continue;
        }
        return set_pointer(hwnd, away[0], away[1]) && wait_for_move_to(hwnd, away[0], away[1]) &&
               set_pointer(hwnd, x, y);
    }
    (void)std::fputs("win32_mouse_sendinput_test: no away point differs from the target and the "
                     "pointer; the test is refused\n",
                     stderr);
    return false;
}

// Precondition, not a retry: the system routes input to the window only once it has the pointer
// over it, and an earlier case can leave the pointer on the same point. The wait ends by event: a
// WM_MOUSEMOVE that this window received at the requested client point, and the focus on it.
bool wait_for_delivery(HWND hwnd, LONG x, LONG y) {
    return wait_until(
        [&] {
            return g_last_move.hwnd == hwnd && g_last_move.x == x && g_last_move.y == y &&
                   ::GetFocus() == hwnd;
        },
        "win32_mouse_sendinput_test: the system did not deliver input to the window within 5 s "
        "(no WM_MOUSEMOVE at the requested point, or the focus is on another window)");
}

// The two windows, the route and the live step.
struct fixture {
    explicit fixture(bool want_hook = hook_requested()) {
        // Each case counts its own messages: the ring and the last move of an earlier case must not
        // be read as this case's events (the first wheel of a later case was judged on them).
        g_seen_count = 0;
        g_last_move = mouse_move_seen{};
        g_move_count = 0;
        g_trace_count = 0;
        g_last_set = set_cursor_record{};
        g_before = pre_request_record{};
        g_type_count = {};
        g_other_count = 0;
        ++g_case_ordinal;
        g_same_point_requests = 0;
        g_ll.events = 0;
        g_ll.moves = 0;
        g_ll.last_x = 0;
        g_ll.last_y = 0;
        g_ll.install_error = 0;
        if (want_hook) {
            g_ll.handle = ::SetWindowsHookExW(WH_MOUSE_LL, &low_level_mouse_hook,
                                              ::GetModuleHandleW(nullptr), 0);
            if (g_ll.handle == nullptr) {
                g_ll.install_error = ::GetLastError();
            }
        }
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
        pump_messages();
        const bool hooked = g_ll.handle != nullptr;
        if (hooked) {
            static_cast<void>(::UnhookWindowsHookEx(g_ll.handle));
            g_ll.handle = nullptr;
        }
        other.close();
        window.close();
        display.close();
        // Timing of the case, printed on every run, so a run with the hook and one without it can
        // be compared on the same runner (the hook is only on when GLINTFX_WHEEL_HOOK=1).
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(clock_type::now() - started);
        (void)std::fprintf(stderr,
                           "win32_mouse_sendinput_test: case ordinal=%zu hook=%d elapsed_ms=%lld\n",
                           g_case_ordinal, hooked ? 1 : 0, static_cast<long long>(elapsed.count()));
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

    // A left press: exactly one press event must be listed in the step that waits for it, and the
    // button must be down in that same step. Zero and two both refuse.
    bool press_left() {
        if (!send_mouse(MOUSEEVENTF_LEFTDOWN, 0)) {
            static_cast<void>(
                std::fputs("win32_mouse_sendinput_test: SendInput refused a press\n", stderr));
            return false;
        }
        const step_outcome seen = wait_for_event(
            input,
            [](const auto &event) {
                return event.kind == gltfx_input_event_kind::mouse_button_pressed &&
                       event.mouse_button == gltfx_mouse_button::left;
            },
            gltfx_mouse_button::left,
            "win32_mouse_sendinput_test: the press did not reach the window within 5 s");
        if (seen.matching != 1U) {
            (void)std::fprintf(stderr,
                               "win32_mouse_sendinput_test: expected 1 press event, got %zu\n",
                               seen.matching);
            return false;
        }
        return seen.held;
    }

    // A left release: exactly one release event, with the button up in that same step.
    bool release_left() {
        if (!send_mouse(MOUSEEVENTF_LEFTUP, 0)) {
            static_cast<void>(
                std::fputs("win32_mouse_sendinput_test: SendInput refused a release\n", stderr));
            return false;
        }
        const step_outcome seen = wait_for_event(
            input,
            [](const auto &event) {
                return event.kind == gltfx_input_event_kind::mouse_button_released &&
                       event.mouse_button == gltfx_mouse_button::left;
            },
            gltfx_mouse_button::left,
            "win32_mouse_sendinput_test: the release did not reach the window within 5 s");
        if (seen.matching != 1U) {
            (void)std::fprintf(stderr,
                               "win32_mouse_sendinput_test: expected 1 release event, got %zu\n",
                               seen.matching);
            return false;
        }
        return !seen.held;
    }

    const clock_type::time_point started = clock_type::now();
    bool ready = false;
    win32_display_adapter display;
    win32_window_adapter window;
    win32_window_adapter other;
    key_state_reader reader = system_key_state_reader();
    window_input input{keyboard_sources{reader, &system_map, &next_message, &message_time}};
};

// DwmFlush waits for the next frame the compositor presents. Measured by a third party on this same
// runner (code-yeongyu/oh-my-openagent PR 9098; not reproduced here yet): after a window is raised,
// the compositor takes its new order for the wheel only at that frame, so a wheel sent sooner can
// reach no window. Their numbers: 0 of 6 wheels after 5 ms, 3 of 6 after 16 ms, 6 of 6 after one
// DwmFlush. It is a wait on the compositor, never a sleep. It runs before wait_for_delivery,
// because a new window enters the delivery only after one frame. dwmapi.dll is not linked: the
// function is resolved at run time, the way win32_window_capture.cpp does it, so no new import
// reaches the link.
using dwm_flush_function = HRESULT(WINAPI *)();

// Returns false (the test refuses, with the cause on stderr) when DwmFlush cannot be found. A
// failing HRESULT is only printed: then the window order is what the window manager already has.
bool wait_for_next_frame() {
    const HMODULE dwmapi = ::LoadLibraryW(L"dwmapi.dll");
    const auto raw = dwmapi == nullptr ? nullptr : ::GetProcAddress(dwmapi, "DwmFlush");
    if (raw == nullptr) {
        (void)std::fprintf(stderr,
                           "win32_mouse_sendinput_test: DwmFlush is not available (dwmapi.dll %s); "
                           "the wheel would race the window raise, so the test refuses\n",
                           dwmapi == nullptr ? "did not load" : "has no DwmFlush export");
        return false;
    }
    const auto dwm_flush = reinterpret_cast<dwm_flush_function>(raw);
    const auto started = clock_type::now();
    const HRESULT result = dwm_flush();
    const std::chrono::duration<double, std::milli> took = clock_type::now() - started;
    (void)std::fprintf(
        stderr, "win32_mouse_sendinput_test: DwmFlush before the wheel: hresult=0x%08lX, %.3f ms\n",
        static_cast<unsigned long>(result), took.count());
    return true;
}

// A wheel step of the window that was given the focus and the pointer. Rule 3 is applied here: the
// pointer is placed inside the window before the event is sent. The wheel is awaited by its own
// event, in the step that lists it; there is no sentinel, because nothing orders the wheel
// against a key, so the test must not assume that it does.
bool wheel_over_focused_window(fixture &f, DWORD delta, step_outcome &seen) {
    if (!f.show_inactive(f.window) || !f.focus(f.window)) {
        return false;
    }
    // place_pointer moves away first, so the move to (10, 10) is a real move even when an earlier
    // case left the pointer on that point.
    if (!place_pointer(f.window.native_handle(), 10, 10)) {
        return false;
    }
    if (!wait_for_next_frame()) {
        return false;
    }
    if (!wait_for_delivery(f.window.native_handle(), 10, 10)) {
        return false;
    }
    if (!send_mouse(MOUSEEVENTF_WHEEL, delta)) {
        return false;
    }
    const auto is_wheel = [](const auto &event) {
        return event.kind == gltfx_input_event_kind::wheel_scrolled;
    };
    seen = wait_for_event(
        f.input, is_wheel, gltfx_mouse_button::left,
        "win32_mouse_sendinput_test: the wheel step did not reach the window within 5 s "
        "(no WM_MOUSEWHEEL message, or the system or the library dropped it)");
    if (seen.matching == 0) {
        // Diagnostic only, never a retry: one more wheel step tells a timing miss (it arrives)
        // from a runner that delivers no wheel at all (it does not). The case stays red either way,
        // because `seen` is the outcome of the first step.
        const bool sent_again = send_mouse(MOUSEEVENTF_WHEEL, delta);
        const step_outcome again = wait_for_event(
            f.input, is_wheel, gltfx_mouse_button::left,
            "win32_mouse_sendinput_test: second wheel step (diagnostic) did not reach the window");
        (void)std::fprintf(
            stderr,
            "win32_mouse_sendinput_test: second wheel step (diagnostic, not a retry): "
            "sent=%d arrived=%d\n",
            sent_again ? 1 : 0, again.matching > 0 ? 1 : 0);
    }
    return true;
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
}

GLINTFX_TEST(the_wheel_with_focus_and_the_mouse_over_the_window_is_listed) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    step_outcome seen{};
    GLINTFX_CHECK(wheel_over_focused_window(f, static_cast<DWORD>(WHEEL_DELTA), seen));
    GLINTFX_CHECK_EQ(seen.matching, 1U);
}

GLINTFX_TEST(wheel_away_from_the_user_is_positive) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    step_outcome seen{};
    GLINTFX_CHECK(wheel_over_focused_window(f, static_cast<DWORD>(WHEEL_DELTA), seen));
    GLINTFX_CHECK_EQ(seen.matching, 1U);
    GLINTFX_CHECK(seen.positive_notch);
}

// Control of the diagnostic hook, its own case, with the hook on. It runs only under the opt-in
// (GLINTFX_WHEEL_HOOK=1): without it the case returns at once and no hook is installed. The
// assertion is only that the hook sees a SendInput move (so a hook that reads zero in the wheel
// cases can be trusted to be blind, or not, for a stated reason). Whether it sees SetCursorPos is
// measured and printed, not asserted: that is the open question of hypothesis H3, and this case
// does not answer it by design.
GLINTFX_TEST(hook_control_sees_sendinput_move) {
    if (!hook_requested()) {
        return;
    }
    fixture f(true);
    GLINTFX_CHECK(f.ready);
    GLINTFX_CHECK(g_ll.handle != nullptr);
    if (!f.ready || g_ll.handle == nullptr) {
        return;
    }
    const std::size_t moves_before_sendinput = g_ll.moves;
    INPUT move{};
    move.type = INPUT_MOUSE;
    move.mi.dx = 5;
    move.mi.dy = 0;
    move.mi.dwFlags = MOUSEEVENTF_MOVE;
    const bool sent = ::SendInput(1, &move, sizeof(INPUT)) == 1;
    GLINTFX_CHECK(sent);
    const bool sendinput_seen = pump_until_moves(moves_before_sendinput + 1);
    GLINTFX_CHECK(sendinput_seen);
    move.mi.dx = -5;
    static_cast<void>(::SendInput(1, &move, sizeof(INPUT)));
    static_cast<void>(pump_until_moves(moves_before_sendinput + 2));

    POINT cursor{};
    static_cast<void>(::GetCursorPos(&cursor));
    const std::size_t moves_before_setcursor = g_ll.moves;
    const bool setcursor_requested = ::SetCursorPos(cursor.x + 7, cursor.y) != FALSE;
    const bool setcursor_seen = pump_until_moves(moves_before_setcursor + 1);
    static_cast<void>(::SetCursorPos(cursor.x, cursor.y));
    static_cast<void>(pump_until_moves(moves_before_setcursor + 2));
    (void)std::fprintf(stderr,
                       "win32_mouse_sendinput_test: hook control: SendInput move seen=%d; "
                       "SetCursorPos requested=%d seen=%d (measured, not asserted)\n",
                       sendinput_seen ? 1 : 0, setcursor_requested ? 1 : 0, setcursor_seen ? 1 : 0);
}

} // namespace

#endif // defined(_WIN32)
