// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

// win32_mouse_wheel_diag.hpp - instrumentation of win32_mouse_sendinput_test_diag, the
// executable the measurement of the intermittent mouse failure runs
// (.github/workflows/diag-roda-windows.yml).
// Included by win32_mouse_sendinput_test.cpp only, and empty unless GLINTFX_WHEEL_DIAG is defined:
// the executable in ctest carries none of it, not even the read of an environment variable.
//
// It adds: a picture of the system before every injection (printed when a case fails); the desktop
// and session of the process; a low level mouse hook on a thread of its own, with a heartbeat at
// the end of each case that proves the hook is still installed; a screen capture on failure; the
// choice of moving the pointer by absolute SendInput; and a control case that asserts the
// instrument works.
//
// Environment, read only here:
//   GLINTFX_WHEEL_MOVE=sendinput  the pointer moves by absolute SendInput, not by SetCursorPos
//   GLINTFX_WHEEL_CONTROL=1       registers the control case
//   GLINTFX_WHEEL_DIAG_DIR        folder of the screen captures; no capture without it
//   GLINTFX_WHEEL_TAG             name of the process in the capture file names

#if defined(_WIN32) && defined(GLINTFX_WHEEL_DIAG)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace wheel_diag {

// --- environment, read once -------------------------------------------------

inline std::wstring environment(const wchar_t *name) {
    std::array<wchar_t, 512> value{};
    const DWORD length =
        ::GetEnvironmentVariableW(name, value.data(), static_cast<DWORD>(value.size()));
    if (length == 0 || length >= value.size()) {
        return {};
    }
    return std::wstring{value.data(), length};
}

struct settings {
    bool move_by_sendinput = environment(L"GLINTFX_WHEEL_MOVE") == L"sendinput";
    std::wstring capture_dir = environment(L"GLINTFX_WHEEL_DIAG_DIR");
    std::wstring tag = environment(L"GLINTFX_WHEEL_TAG");
};

// --- the low level hook, on its own thread ------------------------------------

struct hook_counters {
    std::atomic<std::uint64_t> events{0};
    std::atomic<std::uint64_t> moves{0};
    std::atomic<std::uint64_t> injected_moves{0};
    std::atomic<LONG> last_x{0};
    std::atomic<LONG> last_y{0};
    std::atomic<DWORD> last_tick{0};
    std::atomic<HANDLE> moved{nullptr};
};
inline hook_counters g_hook;

// It only counts and passes on: a slow low level hook is removed by the system without warning.
inline LRESULT CALLBACK low_level_mouse_hook(int code, WPARAM wparam, LPARAM lparam) noexcept {
    if (code == HC_ACTION) {
        ++g_hook.events;
        if (wparam == WM_MOUSEMOVE) {
            const auto *info = reinterpret_cast<const MSLLHOOKSTRUCT *>(lparam);
            g_hook.last_x = info->pt.x;
            g_hook.last_y = info->pt.y;
            g_hook.last_tick = info->time;
            if ((info->flags & LLMHF_INJECTED) != 0) {
                ++g_hook.injected_moves;
            }
            ++g_hook.moves;
            static_cast<void>(::SetEvent(g_hook.moved.load()));
        }
    }
    return ::CallNextHookEx(nullptr, code, wparam, lparam);
}

class hook_thread {
  public:
    hook_thread() : ready_(::CreateEventW(nullptr, TRUE, FALSE, nullptr)) {
        g_hook.moved = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
        thread_ = std::thread([this] { run(); });
        static_cast<void>(::WaitForSingleObject(ready_, 5000));
    }

    ~hook_thread() {
        static_cast<void>(::PostThreadMessageW(thread_id_.load(), WM_QUIT, 0, 0));
        thread_.join();
        static_cast<void>(::CloseHandle(ready_));
        static_cast<void>(::CloseHandle(g_hook.moved.load()));
    }

    hook_thread(const hook_thread &) = delete;
    hook_thread &operator=(const hook_thread &) = delete;
    hook_thread(hook_thread &&) = delete;
    hook_thread &operator=(hook_thread &&) = delete;

    [[nodiscard]] bool installed() const noexcept { return installed_.load(); }

  private:
    void run() noexcept {
        MSG msg{};
        // Creates the queue of this thread before anyone posts the quit message to it.
        static_cast<void>(::PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE));
        thread_id_ = ::GetCurrentThreadId();
        const HHOOK hook =
            ::SetWindowsHookExW(WH_MOUSE_LL, &low_level_mouse_hook, ::GetModuleHandleW(nullptr), 0);
        installed_ = hook != nullptr;
        if (hook == nullptr) {
            (void)std::fprintf(stderr, "DIAG hook not installed GetLastError=%lu\n",
                               static_cast<unsigned long>(::GetLastError()));
        }
        static_cast<void>(::SetEvent(ready_));
        while (::GetMessageW(&msg, nullptr, 0, 0) > 0) {
        }
        if (hook != nullptr) {
            static_cast<void>(::UnhookWindowsHookEx(hook));
        }
    }

    HANDLE ready_ = nullptr;
    std::atomic<DWORD> thread_id_{0};
    std::atomic<bool> installed_{false};
    std::thread thread_;
};

// Waits for the hook to count a move past `before`, on the event the hook sets, never on a sleep.
inline bool wait_for_hook_move(std::uint64_t before, DWORD budget_ms) noexcept {
    const ULONGLONG deadline = ::GetTickCount64() + budget_ms;
    while (g_hook.moves.load() <= before) {
        const ULONGLONG now = ::GetTickCount64();
        if (now >= deadline) {
            return false;
        }
        static_cast<void>(
            ::WaitForSingleObject(g_hook.moved.load(), static_cast<DWORD>(deadline - now)));
    }
    return true;
}

// --- desktop and session ------------------------------------------------------

inline std::wstring desktop_name(HDESK desktop) {
    std::array<wchar_t, 128> name{};
    DWORD needed = 0;
    if (desktop == nullptr ||
        ::GetUserObjectInformationW(desktop, UOI_NAME, name.data(),
                                    static_cast<DWORD>(name.size() * sizeof(wchar_t)),
                                    &needed) == FALSE) {
        return L"?";
    }
    return std::wstring{name.data()};
}

inline std::wstring thread_desktop_name() {
    return desktop_name(::GetThreadDesktop(::GetCurrentThreadId()));
}

inline std::wstring input_desktop_name() {
    const HDESK input = ::OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
    std::wstring name = desktop_name(input);
    if (input != nullptr) {
        static_cast<void>(::CloseDesktop(input));
    }
    return name;
}

// --- the picture taken before every injection ---------------------------------

struct snapshot {
    ULONGLONG tick = 0;
    const char *what = "";
    HWND foreground = nullptr;
    bool foreground_is_ours = false;
    HWND focus = nullptr;
    POINT cursor{};
    HWND under = nullptr;
    BOOL gui_ok = FALSE;
    GUITHREADINFO gui{};
    SHORT left = 0;
    SHORT right = 0;
    SHORT middle = 0;
};

struct snapshot_ring {
    std::array<snapshot, 48> entries{};
    std::size_t count = 0;
};
inline snapshot_ring g_ring;

inline void take_snapshot(const char *what) noexcept {
    snapshot shot{};
    shot.tick = ::GetTickCount64();
    shot.what = what;
    shot.foreground = ::GetForegroundWindow();
    DWORD owner = 0;
    static_cast<void>(::GetWindowThreadProcessId(shot.foreground, &owner));
    shot.foreground_is_ours = owner == ::GetCurrentProcessId();
    shot.focus = ::GetFocus();
    static_cast<void>(::GetCursorPos(&shot.cursor));
    shot.under = ::WindowFromPoint(shot.cursor);
    shot.gui.cbSize = sizeof(GUITHREADINFO);
    shot.gui_ok = ::GetGUIThreadInfo(0, &shot.gui);
    shot.left = ::GetAsyncKeyState(VK_LBUTTON);
    shot.right = ::GetAsyncKeyState(VK_RBUTTON);
    shot.middle = ::GetAsyncKeyState(VK_MBUTTON);
    g_ring.entries[g_ring.count % g_ring.entries.size()] = shot;
    ++g_ring.count;
}

inline void print_snapshots() noexcept {
    const std::size_t kept =
        g_ring.count < g_ring.entries.size() ? g_ring.count : g_ring.entries.size();
    for (std::size_t i = 0; i < kept; ++i) {
        const snapshot &shot = g_ring.entries[(g_ring.count - kept + i) % g_ring.entries.size()];
        (void)std::fprintf(
            stderr,
            "  DIAG before %s tick=%llu fg=%p ours=%d focus=%p cursor=(%ld,%ld) under=%p gui=%d "
            "active=%p gui_focus=%p capture=%p flags=0x%lX buttons=%d%d%d\n",
            shot.what, static_cast<unsigned long long>(shot.tick),
            static_cast<void *>(shot.foreground), static_cast<int>(shot.foreground_is_ours),
            static_cast<void *>(shot.focus), static_cast<long>(shot.cursor.x),
            static_cast<long>(shot.cursor.y), static_cast<void *>(shot.under),
            static_cast<int>(shot.gui_ok), static_cast<void *>(shot.gui.hwndActive),
            static_cast<void *>(shot.gui.hwndFocus), static_cast<void *>(shot.gui.hwndCapture),
            static_cast<unsigned long>(shot.gui.flags), (shot.left & 0x8000) != 0 ? 1 : 0,
            (shot.right & 0x8000) != 0 ? 1 : 0, (shot.middle & 0x8000) != 0 ? 1 : 0);
    }
}

// --- one session per process, made by the first case ---------------------------

struct session {
    session() {
        DWORD id = 0;
        static_cast<void>(::ProcessIdToSessionId(::GetCurrentProcessId(), &id));
        (void)std::fprintf(stderr, "DIAG desktop thread=%ls input=%ls session=%lu\n",
                           thread_desktop_name().c_str(), input_desktop_name().c_str(),
                           static_cast<unsigned long>(id));
    }
    settings options;
    hook_thread hook;
    bool captured_this_case = false;
};

inline session &instance() {
    static session running;
    return running;
}

// --- the pointer move, by the arm's choice ------------------------------------

// The smallest value of the 0..65535 range that the system maps back to `offset` pixels.
inline LONG normalized(LONG offset, int extent) noexcept {
    return static_cast<LONG>((static_cast<long long>(offset) * 65536 + extent - 1) / extent);
}

inline bool send_absolute(POINT point) noexcept {
    const int left = ::GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int top = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int width = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int height = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (width <= 0 || height <= 0) {
        return false;
    }
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
    input.mi.dx = normalized(point.x - left, width);
    input.mi.dy = normalized(point.y - top, height);
    return ::SendInput(1, &input, sizeof(INPUT)) == 1;
}

inline BOOL move_pointer(POINT point) noexcept {
    take_snapshot("move");
    if (!instance().options.move_by_sendinput) {
        return ::SetCursorPos(point.x, point.y);
    }
    return send_absolute(point) ? TRUE : FALSE;
}

// --- screen capture -----------------------------------------------------------

inline bool write_all(HANDLE file, const void *data, DWORD size) noexcept {
    DWORD written = 0;
    return ::WriteFile(file, data, size, &written, nullptr) != FALSE && written == size;
}

inline bool write_bitmap(const std::wstring &path, const BITMAPINFOHEADER &header,
                         const void *pixels, DWORD size) noexcept {
    const HANDLE file = ::CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                      FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    BITMAPFILEHEADER prefix{};
    prefix.bfType = 0x4D42;
    prefix.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    prefix.bfSize = prefix.bfOffBits + size;
    const bool ok = write_all(file, &prefix, sizeof(prefix)) &&
                    write_all(file, &header, sizeof(header)) && write_all(file, pixels, size);
    static_cast<void>(::CloseHandle(file));
    return ok;
}

inline bool capture_screen(const std::wstring &path) noexcept {
    const int left = ::GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int top = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int width = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int height = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    const HDC screen = ::GetDC(nullptr);
    const HDC memory = ::CreateCompatibleDC(screen);
    void *pixels = nullptr;
    const HBITMAP bitmap = ::CreateDIBSection(screen, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    bool ok = false;
    if (memory != nullptr && bitmap != nullptr && pixels != nullptr) {
        const HGDIOBJ previous = ::SelectObject(memory, bitmap);
        if (::BitBlt(memory, 0, 0, width, height, screen, left, top, SRCCOPY | CAPTUREBLT) !=
            FALSE) {
            static_cast<void>(::GdiFlush());
            ok = write_bitmap(path, info.bmiHeader, pixels,
                              static_cast<DWORD>(width) * static_cast<DWORD>(height) * 4U);
        }
        static_cast<void>(::SelectObject(memory, previous));
    }
    if (bitmap != nullptr) {
        static_cast<void>(::DeleteObject(bitmap));
    }
    if (memory != nullptr) {
        static_cast<void>(::DeleteDC(memory));
    }
    static_cast<void>(::ReleaseDC(nullptr, screen));
    return ok;
}

// --- what the test calls --------------------------------------------------------

inline void begin_case(unsigned index) {
    session &running = instance();
    running.captured_this_case = false;
    g_ring.count = 0;
    const std::wstring thread = thread_desktop_name();
    const std::wstring input = input_desktop_name();
    if (thread != input) {
        (void)std::fprintf(stderr, "DIAG desktop_mismatch case=%u thread=%ls input=%ls\n", index,
                           thread.c_str(), input.c_str());
    }
    take_snapshot("case_begin");
}

// The heartbeat: a low level hook can be removed without any notice, so at the end of each case a
// move of one pixel and back must raise the hook's count. With alive=0 the hook counts of that case
// mean nothing.
inline void end_case(unsigned index) noexcept {
    take_snapshot("case_end");
    const std::uint64_t before = g_hook.moves.load();
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    input.mi.dx = 1;
    static_cast<void>(::SendInput(1, &input, sizeof(INPUT)));
    input.mi.dx = -1;
    static_cast<void>(::SendInput(1, &input, sizeof(INPUT)));
    const bool alive = wait_for_hook_move(before, 1000);
    (void)std::fprintf(stderr, "DIAG heartbeat case=%u alive=%d\n", index, alive ? 1 : 0);
}

inline void report_failure(unsigned index) noexcept {
    session &running = instance();
    print_snapshots();
    (void)std::fprintf(
        stderr,
        "  DIAG hook installed=%d events=%llu moves=%llu injected_moves=%llu last=(%ld,%ld) "
        "last_tick=%lu\n",
        static_cast<int>(running.hook.installed()),
        static_cast<unsigned long long>(g_hook.events.load()),
        static_cast<unsigned long long>(g_hook.moves.load()),
        static_cast<unsigned long long>(g_hook.injected_moves.load()),
        static_cast<long>(g_hook.last_x.load()), static_cast<long>(g_hook.last_y.load()),
        static_cast<unsigned long>(g_hook.last_tick.load()));
    if (running.options.capture_dir.empty() || running.captured_this_case) {
        return;
    }
    running.captured_this_case = true;
    const std::wstring path = running.options.capture_dir + L"\\" + running.options.tag + L"-case" +
                              std::to_wstring(index) + L".bmp";
    (void)std::fprintf(stderr, "  DIAG capture saved=%d file=%ls\n", capture_screen(path) ? 1 : 0,
                       path.c_str());
}

// --- the control case ----------------------------------------------------------

inline DWORD last_input_tick() noexcept {
    LASTINPUTINFO info{};
    info.cbSize = sizeof(LASTINPUTINFO);
    return ::GetLastInputInfo(&info) != FALSE ? info.dwTime : 0;
}

inline bool history_has(POINT point) noexcept {
    MOUSEMOVEPOINT wanted{};
    wanted.x = point.x & 0xFFFF;
    wanted.y = point.y & 0xFFFF;
    std::array<MOUSEMOVEPOINT, 4> found{};
    return ::GetMouseMovePointsEx(sizeof(MOUSEMOVEPOINT), &wanted, found.data(),
                                  static_cast<int>(found.size()), GMMP_USE_DISPLAY_POINTS) > 0;
}

// The position may show after the call returns: read it until it matches or one second passes.
inline bool cursor_arrives_at(POINT wanted) noexcept {
    const ULONGLONG deadline = ::GetTickCount64() + 1000;
    for (;;) {
        POINT now{};
        if (::GetCursorPos(&now) != FALSE && now.x == wanted.x && now.y == wanted.y) {
            return true;
        }
        if (::GetTickCount64() >= deadline) {
            (void)std::fprintf(stderr, "DIAG control absolute move asked=(%ld,%ld) at=(%ld,%ld)\n",
                               static_cast<long>(wanted.x), static_cast<long>(wanted.y),
                               static_cast<long>(now.x), static_cast<long>(now.y));
            return false;
        }
        static_cast<void>(::MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT));
    }
}

// Asserted: the hook is installed and sees a move by SendInput, and the absolute move of the
// sendinput arm lands on the exact pixel. Measured and printed, not asserted: what a SetCursorPos
// looks like to the hook, to the move history and to GetLastInputInfo. SetCursorPos comes first,
// while the last input of the system is still older than this process.
inline void control_case() {
    session &running = instance();
    GLINTFX_CHECK(running.hook.installed());
    POINT start{};
    GLINTFX_CHECK(::GetCursorPos(&start) != FALSE);
    const POINT asked{start.x >= 400 ? start.x - 37 : start.x + 37, start.y};
    DWORD before = last_input_tick();
    DWORD called_at = ::GetTickCount();
    std::uint64_t moves = g_hook.moves.load();
    const BOOL returned = ::SetCursorPos(asked.x, asked.y);
    const bool seen_set = wait_for_hook_move(moves, 1000);
    (void)std::fprintf(stderr,
                       "DIAG control setcursorpos returned=%d hook_saw=%d in_history=%d "
                       "last_input_before=%lu tick_at_call=%lu last_input_after=%lu\n",
                       static_cast<int>(returned), seen_set ? 1 : 0, history_has(asked) ? 1 : 0,
                       static_cast<unsigned long>(before), static_cast<unsigned long>(called_at),
                       static_cast<unsigned long>(last_input_tick()));

    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    input.mi.dx = 5;
    before = last_input_tick();
    called_at = ::GetTickCount();
    moves = g_hook.moves.load();
    const UINT accepted = ::SendInput(1, &input, sizeof(INPUT));
    const bool seen_send = wait_for_hook_move(moves, 1000);
    (void)std::fprintf(stderr,
                       "DIAG control sendinput accepted=%u hook_saw=%d last_input_before=%lu "
                       "tick_at_call=%lu last_input_after=%lu\n",
                       accepted, seen_send ? 1 : 0, static_cast<unsigned long>(before),
                       static_cast<unsigned long>(called_at),
                       static_cast<unsigned long>(last_input_tick()));
    GLINTFX_CHECK(accepted == 1);
    GLINTFX_CHECK(seen_send);

    constexpr std::array<POINT, 4> targets{{{200, 160}, {601, 433}, {493, 41}, {10, 10}}};
    for (const POINT &target : targets) {
        GLINTFX_CHECK(send_absolute(target));
        GLINTFX_CHECK(cursor_arrives_at(target));
    }
}

// Registered only when the measurement asks for it, so that "run every case" of the diagnostic
// executable runs the same cases as the test.
struct control_registrar {
    control_registrar() {
        if (environment(L"GLINTFX_WHEEL_CONTROL") == L"1") {
            glintfx::test::register_case(
                {"diag_control_the_hook_sees_the_injected_move", &control_case});
        }
    }
};
inline const control_registrar g_control_registrar{};

} // namespace wheel_diag

#endif // defined(_WIN32) && defined(GLINTFX_WHEEL_DIAG)
