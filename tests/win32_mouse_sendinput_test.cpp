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
#include "harness/mouse_move_verdict.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_slot.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_input.hpp"
#include "win32_mouse_wheel_diag.hpp"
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
// This file builds three executables (tests/CMakeLists.txt). The one in the ctest run is the test.
// The other two exist only with GLINTFX_WHEEL_DIAG=ON, for the measurement of
// .github/workflows/diag-roda-windows.yml: GLINTFX_WHEEL_BASELINE takes the frame wait out of
// place_pointer (the code before that change), and GLINTFX_WHEEL_DIAG adds the instrumentation of
// win32_mouse_wheel_diag.hpp. Neither macro is defined for the executable in ctest.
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

// Queue status samples and WM_MOUSEMOVE taken since the last SetCursorPos of the case
// (WIN32-MOUSE-WHEEL-FLAKE; the rule that reads them is in harness/mouse_move_verdict.hpp).
glintfx::test::move_tally g_since_set{};

// Read just before the pump, whose PeekMessage(PM_REMOVE) drains the queue anyway, so clearing the
// "new since last call" bits here changes nothing the waits see. The high word is what is in the
// queue now. Microsoft calls the answer a hint: PeekMessage may filter a flagged message.
void sample_queue_for_move() noexcept {
    ++g_since_set.polls;
    if ((HIWORD(::GetQueueStatus(QS_MOUSEMOVE)) & QS_MOUSEMOVE) != 0) {
        ++g_since_set.flagged;
    }
}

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

// What the last SendInput of a button or wheel step returned, and what the waits of the case last
// read from the system. Only values that calls already made return are kept, so that a failure
// report can print what was seen before it: nothing here asks the system for anything new, except
// the tick of the send and, when SendInput accepted no event, GetLastError.
struct send_record {
    bool valid = false;
    DWORD flags = 0;
    UINT accepted = 0;
    DWORD error = 0;
    ULONGLONG tick = 0;
};
send_record g_last_send{};

struct seen_state {
    bool cursor_read = false;
    POINT cursor{};
    HWND under = nullptr;
    HWND focus = nullptr;
};
seen_state g_state{};

// Which fixture of the process is running (1 for the first). The measurement reads it from the
// failure report to tell the cases apart.
unsigned g_fixture_count = 0;

HWND note_under(HWND under) noexcept {
    g_state.under = under;
    return under;
}

HWND note_focus(HWND focus) noexcept {
    g_state.focus = focus;
    return focus;
}

// Failure path only: the input the system kept and the state of the foreground thread.
void report_move_history(const char *label, POINT searched) noexcept {
    MOUSEMOVEPOINT wanted{};
    wanted.x = searched.x & 0xFFFF;
    wanted.y = searched.y & 0xFFFF;
    std::array<MOUSEMOVEPOINT, 16> points{};
    ::SetLastError(0);
    const int count =
        ::GetMouseMovePointsEx(sizeof(MOUSEMOVEPOINT), &wanted, points.data(),
                               static_cast<int>(points.size()), GMMP_USE_DISPLAY_POINTS);
    const DWORD error = ::GetLastError();
    (void)std::fprintf(stderr, "  GetMouseMovePointsEx %s=(%ld,%ld) returned=%d GetLastError=%lu\n",
                       label, static_cast<long>(searched.x), static_cast<long>(searched.y), count,
                       static_cast<unsigned long>(error));
    for (int i = 0; i < count; ++i) {
        const MOUSEMOVEPOINT &point = points[static_cast<std::size_t>(i)];
        (void)std::fprintf(stderr, "    history (%d,%d) time=%lu ms\n", point.x, point.y,
                           static_cast<unsigned long>(point.time));
    }
}

void report_foreground_thread() noexcept {
    GUITHREADINFO info{};
    info.cbSize = sizeof(GUITHREADINFO);
    ::SetLastError(0);
    const BOOL ok = ::GetGUIThreadInfo(0, &info);
    const DWORD error = ::GetLastError();
    (void)std::fprintf(stderr,
                       "  GetGUIThreadInfo(foreground) returned=%d flags=0x%lX active=%p focus=%p "
                       "capture=%p move_size=%p GetLastError=%lu\n",
                       static_cast<int>(ok), static_cast<unsigned long>(info.flags),
                       static_cast<void *>(info.hwndActive), static_cast<void *>(info.hwndFocus),
                       static_cast<void *>(info.hwndCapture),
                       static_cast<void *>(info.hwndMoveSize), static_cast<unsigned long>(error));
}

void report_before_the_failure(POINT cursor) noexcept {
    if (g_last_send.valid) {
        (void)std::fprintf(stderr,
                           "  last SendInput flags=0x%lX asked=1 accepted=%u GetLastError=%lu "
                           "tick=%llu ms\n",
                           static_cast<unsigned long>(g_last_send.flags), g_last_send.accepted,
                           static_cast<unsigned long>(g_last_send.error),
                           static_cast<unsigned long long>(g_last_send.tick));
    } else {
        (void)std::fprintf(stderr, "  last SendInput: none in this case\n");
    }
    (void)std::fprintf(stderr,
                       "  last read before the failure: cursor_read=%d cursor=(%ld,%ld) under=%p "
                       "focus=%p\n",
                       static_cast<int>(g_state.cursor_read), static_cast<long>(g_state.cursor.x),
                       static_cast<long>(g_state.cursor.y), static_cast<void *>(g_state.under),
                       static_cast<void *>(g_state.focus));
    report_move_history("at the cursor", cursor);
    if (g_last_set.valid) {
        report_move_history("at the last point asked", g_last_set.asked);
    }
    report_foreground_thread();
}

bool is_recorded(UINT msg) noexcept {
    return msg == WM_MOUSEACTIVATE || msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP ||
           msg == WM_MOUSEWHEEL || msg == WM_MOUSEHWHEEL;
}

// Dispatches every queued message, so the window procedure routes the mouse to window_input.
void pump_messages() noexcept {
    MSG msg{};
    sample_queue_for_move();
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
            ++g_since_set.taken;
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
    // The line before the cause is read by tools/ci/diag_roda_run.py, with the cause after it.
    (void)std::fprintf(stderr, "DIAG fail fixture=%u\n%s\n", g_fixture_count, what);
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
    // Only after a SetCursorPos: before the first one (a focus timeout) no move was asked for.
    if (g_last_set.valid) {
        (void)std::fprintf(stderr,
                           "  since the last SetCursorPos: queue samples=%zu, with a mouse "
                           "move=%zu, WM_MOUSEMOVE taken=%zu\n  verdict: %s\n",
                           g_since_set.polls, g_since_set.flagged, g_since_set.taken,
                           glintfx::test::describe(glintfx::test::judge_move(g_since_set)));
    }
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
    report_before_the_failure(cursor);
#if defined(GLINTFX_WHEEL_DIAG)
    wheel_diag::report_failure(g_fixture_count);
#endif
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
#if defined(GLINTFX_WHEEL_DIAG)
    wheel_diag::take_snapshot("button_or_wheel");
#endif
    ::SetLastError(0);
    const UINT accepted = ::SendInput(1, &input, sizeof(INPUT));
    const DWORD error = accepted == 1 ? 0 : ::GetLastError();
    g_last_send = send_record{true, flags, accepted, error, ::GetTickCount64()};
    return accepted == 1;
}

// The only pointer request of the file (SetCursorPos, or the diagnostic's choice): it records the
// request the failure report prints (point asked, return value, GetLastError) and restarts the
// queue tally. point is in screen coordinates, x and y are the same point in client coordinates,
// for the trace.
bool request_pointer(POINT point, LONG x, LONG y) noexcept {
    trace_pointer(true, x, y);
    g_last_set = set_cursor_record{};
    g_last_set.valid = true;
    g_last_set.asked = point;
    g_since_set = {};
#if defined(GLINTFX_WHEEL_DIAG)
    g_last_set.returned = wheel_diag::move_pointer(point);
#else
    g_last_set.returned = ::SetCursorPos(point.x, point.y);
#endif
    if (g_last_set.returned == FALSE) {
        g_last_set.last_error = ::GetLastError();
        return false;
    }
    return true;
}

// Moves the pointer to a client point of hwnd and reads it back: place_pointer calls it twice, once
// away and once at the target.
bool set_pointer(HWND hwnd, LONG x, LONG y) {
    POINT point{x, y};
    if (::ClientToScreen(hwnd, &point) == FALSE) {
        return false;
    }
    if (!request_pointer(point, x, y)) {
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
            g_state.cursor_read = true;
            g_state.cursor = now;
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
        [&] { return note_under(::WindowFromPoint(point)) == hwnd; },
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

bool wait_for_next_frame(const char *before);

bool place_pointer(HWND hwnd, LONG x, LONG y) {
    constexpr LONG away_points[][2] = {{200, 160}, {280, 200}, {60, 200}};
    // The first SetCursorPos of a placement waits for one composed frame: the window was raised
    // just before (show and focus of the case), and the compositor takes its order only at a frame.
    // The baseline executable leaves the wait out, to measure what it changes.
#if !defined(GLINTFX_WHEEL_BASELINE)
    if (!wait_for_next_frame("placement")) {
        return false;
    }
#endif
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
                   note_focus(::GetFocus()) == hwnd;
        },
        "win32_mouse_sendinput_test: the system did not deliver input to the window within 5 s "
        "(no WM_MOUSEMOVE at the requested point, or the focus is on another window)");
}

// The two windows, the route and the live step.
struct fixture {
    fixture() {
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
        g_since_set = {};
        g_last_send = send_record{};
        g_state = seen_state{};
        ++g_fixture_count;
#if defined(GLINTFX_WHEEL_DIAG)
        wheel_diag::begin_case(g_fixture_count);
#endif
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
#if defined(GLINTFX_WHEEL_DIAG)
        wheel_diag::end_case(g_fixture_count);
#endif
        static_cast<void>(send_mouse(MOUSEEVENTF_LEFTUP, 0));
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
            [&] { return note_focus(::GetFocus()) == target.native_handle(); },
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
// DwmFlush. It is a wait on the compositor, never a sleep. It runs before the first SetCursorPos
// of every placement (place_pointer), and again in the wheel case before wait_for_delivery, because
// a new window enters the delivery only after one frame. dwmapi.dll is not linked: the
// function is resolved at run time, the way win32_window_capture.cpp does it, so no new import
// reaches the link.
using dwm_flush_function = HRESULT(WINAPI *)();

// Returns false (the test refuses, with the cause on stderr) when DwmFlush cannot be found. A
// failing HRESULT is only printed: then the window order is what the window manager already has.
bool wait_for_next_frame(const char *before) {
    const HMODULE dwmapi = ::LoadLibraryW(L"dwmapi.dll");
    const auto raw = dwmapi == nullptr ? nullptr : ::GetProcAddress(dwmapi, "DwmFlush");
    if (raw == nullptr) {
        (void)std::fprintf(stderr,
                           "win32_mouse_sendinput_test: DwmFlush is not available (dwmapi.dll %s); "
                           "the %s would race the window raise, so the test refuses\n",
                           dwmapi == nullptr ? "did not load" : "has no DwmFlush export", before);
        return false;
    }
    const auto dwm_flush = reinterpret_cast<dwm_flush_function>(raw);
    const auto started = clock_type::now();
    const HRESULT result = dwm_flush();
    const std::chrono::duration<double, std::milli> took = clock_type::now() - started;
    (void)std::fprintf(stderr,
                       "win32_mouse_sendinput_test: DwmFlush before the %s: hresult=0x%08lX, "
                       "%.3f ms\n",
                       before, static_cast<unsigned long>(result), took.count());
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
    if (!wait_for_next_frame("wheel")) {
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

// Control of the queue diagnostic, on a real move: it goes red when the sample cannot see a move
// that is there (wrong flag), so "never in queue" in a failure report can be read.
// The queue is not pumped between SetCursorPos and the samples, so the pump cannot take the move
// first. Registered last, so the order of the three cases above, where the flake shows, does not
// change.
GLINTFX_TEST(the_queue_sample_sees_a_real_mouse_move) {
    fixture f;
    GLINTFX_CHECK(f.ready);
    if (!f.ready || !f.show_inactive(f.window) || !f.focus(f.window) ||
        !set_pointer(f.window.native_handle(), 100, 100)) {
        GLINTFX_CHECK(false);
        return;
    }
    // The window was just raised: wait for the compositor to take its new order, so the flake under
    // study in the wheel cases does not decide this one. It is a precondition only; the pump after
    // it drains whatever arrived meanwhile, so the samples below still see only the next move.
    GLINTFX_CHECK(wait_for_next_frame("move"));
    pump_messages();
    POINT target{120, 110};
    GLINTFX_CHECK(::ClientToScreen(f.window.native_handle(), &target) != FALSE);
    GLINTFX_CHECK(request_pointer(target, 120, 110));
    const auto deadline = clock_type::now() + k_deadline;
    while (g_since_set.flagged == 0 && clock_type::now() < deadline) {
        sample_queue_for_move();
        static_cast<void>(::MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT));
    }
    if (g_since_set.flagged == 0) {
        report_pointer_cause("win32_mouse_sendinput_test: the queue sample did not show the mouse "
                             "move within 5 s");
    }
    GLINTFX_CHECK(g_since_set.flagged > 0);
    GLINTFX_CHECK(wait_until(
        [] { return g_since_set.taken > 0; },
        "win32_mouse_sendinput_test: the queue showed a mouse move and the pump never took it"));
}

} // namespace

#endif // defined(_WIN32)
