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

// platform/win32/first_present_map.hpp - WIN-MAP-FIRST-PRESENT (D-W8-38,
// D-W5-8, GODS_LAWS.md GL-04/GL-17/GL-19): the one atom that makes the FIRST
// presented frame show the window on Windows, as the first committed
// buffer maps the surface on Wayland ("mapear e de quem anexa buffer").
// open() never shows the window (D-W5-13); the context adapter owns one
// of these and asks it, once, right before the first SwapBuffers.
//
// "Never shown yet" is not "hidden": the caller must NOT answer
// skipped_hidden for a window that was never shown, or the loop would
// never draw the frame that maps it. Only IsIconic() means hidden.
//
// Parity with Wayland, where mapping is unconditional: the window
// appears even when the launcher passed SW_HIDE in STARTUPINFO (the pain
// that made libuv split HIDE_GUI). The first ShowWindow() call of a
// process takes its nCmdShow from STARTUPINFO instead of the argument
// (learn.microsoft.com/windows/win32/api/winuser/nf-winuser-showwindow,
// Remarks), so a hidden-launch can swallow it; SetWindowPos() with
// SWP_SHOWWINDOW has no such rule and is the documented second step.
// Activation is requested (SW_SHOW, no SWP_NOACTIVATE) and arbitrated by
// the system, never promised or measured.
//
// Pinning to the HWND is the caller's: this class owns nothing, only the
// "already done" fact.
namespace glintfx::platform {

// Shows `window` now and returns 0 when it is visible afterwards, else a
// NON-ZERO Win32 error code: the failing call's own GetLastError() when it
// reported one, ERROR_INVALID_WINDOW_HANDLE for a null window, and
// ERROR_INVALID_STATE when the window simply stayed invisible with no
// error reported (GetLastError() can be 0 on a failure, so 0 never means
// "failed" here).
[[nodiscard]] DWORD show_window_now(HWND window) noexcept;

// The seam the order and failure tests use (GODS_LAWS.md GL-04/GL-20): same
// signature as show_window_now(). Production never replaces it.
using first_present_show_fn = DWORD (*)(HWND) noexcept;

class first_present_map {
  public:
    // 0 when the window is visible afterwards (already mapped, or mapped
    // by this call); else the non-zero error code of show_window_now(),
    // in which case the next call tries again. NEVER shows a window a
    // second time once it succeeded: a window hidden later by someone
    // else stays hidden.
    [[nodiscard]] DWORD map_once(HWND window) noexcept;

    [[nodiscard]] bool done() const noexcept { return m_done; }

    // A context that is closed and reopened (maybe on another window)
    // starts over: the new window was never shown.
    void reset() noexcept { m_done = false; }

    // nullptr restores show_window_now().
    void set_show_for_test(first_present_show_fn show) noexcept {
        m_show = show != nullptr ? show : &show_window_now;
    }

  private:
    bool m_done = false;
    first_present_show_fn m_show = &show_window_now;
};

} // namespace glintfx::platform

#endif // defined(_WIN32)
