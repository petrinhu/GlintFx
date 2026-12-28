// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>

// platform/win32/window_message.hpp - WIN-INPUT commit 1 (ordem-win-input.md
// §1.1, atom 1): one window message as a value, the list of messages that
// belong to the input route, and the pointer pair a window hands to its route.
//
// WHY A MARK: the shared window procedure (display_adapter.cpp) also receives
// input messages for the message-only display window, whose GWLP_USERDATA holds
// a win32_display_adapter*, not a win32_window_adapter*. Only a window that
// open() created and marked may reach the route. The mark lives in the window's
// extra slot, reserved per window by the class (cbWndExtra). The window
// procedure writes it during WM_NCCREATE, and only when the create parameter is
// a birth record with the matching label; close() clears it before
// DestroyWindow. Every message the route answers is checked against the mark
// BEFORE the GWLP_USERDATA pointer is cast; an unmarked window falls through to
// DefWindowProcW.
namespace glintfx::platform {

struct win32_window_message {
    HWND hwnd = nullptr;
    UINT msg = 0;
    WPARAM wparam = 0;
    LPARAM lparam = 0;
    std::uint32_t dpi = 96;
};

// The mouse messages the input route takes (WIN-INPUT atom 13): the window mouse decides each one.
constexpr bool is_pointer_message(UINT msg) noexcept {
    switch (msg) {
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP:
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
    case WM_MOUSELEAVE:
    case WM_CAPTURECHANGED:
    case WM_MOUSEACTIVATE:
        return true;
    default:
        return false;
    }
}

// The messages the input route consumes: keyboard, focus, the window menu key
// (WM_SYSCOMMAND), and the size-loop notifications whose release handling the
// keyboard needs (I14), and the mouse messages of the window mouse (atom 13).
constexpr bool is_input_message(UINT msg) noexcept {
    switch (msg) {
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_SYSCOMMAND:
    case WM_ENTERSIZEMOVE:
    case WM_EXITSIZEMOVE:
    case WM_EXITMENULOOP:
        return true;
    default:
        return is_pointer_message(msg);
    }
}

// A route is a context plus a plain function pointer: no virtual call, no
// allocation, and a route with no handler (nullptr) consumes nothing.
struct win32_input_route {
    void *context = nullptr;
    // noexcept: handle runs inside the C window procedure (GL-22).
    bool (*handle)(void *context, const win32_window_message &message,
                   LRESULT &out_result) noexcept = nullptr;
};

// The extra slot index reserved per window by win32_display_adapter::open(),
// and the value open() writes there. Never 0: an unmarked window reads 0.
inline constexpr int k_input_mark_slot = 0;
inline constexpr LONG_PTR k_input_mark = 0x474C4E58; // "GLNX"

// The birth record: the only lpParam that makes the shared window procedure
// install a route owner. It is written by win32_window_adapter::open() and read
// during WM_NCCREATE, before any other message reaches the window. A create
// parameter whose label does not match is ignored, so a pointer alone is never
// taken for a window that was created by this adapter.
struct win32_window_birth {
    LONG_PTR label = 0;
    void *owner = nullptr;
};

} // namespace glintfx::platform

#endif // defined(_WIN32)
