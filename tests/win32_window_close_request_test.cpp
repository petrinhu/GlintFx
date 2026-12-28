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

#include <cstdio>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/window_adapter.hpp"

// win32_window_close_request_test.cpp - X-2 (docs/plano-w6a-janela.md
// fatia 9, sec. 5 risk 6): the REAL half of "close pegajoso" -
// win32_message_translation_test.cpp already proves handle_message()
// marks the one-way latch and reports the message as HANDLED against a
// synthetic call with no window at all; THIS fixture opens a real
// window on the real windows-latest runner (the same interactive
// window station tests/win32_runner_probe_test.cpp already measured
// live there) and sends a real WM_CLOSE to prove the OTHER half of the
// risk: that a WM_CLOSE forwarded to DefWindowProcW would have called
// DestroyWindow already, leaving this adapter's own HWND dangling
// while close_requested() stayed true - IsWindow() still answering
// TRUE afterward is what proves that never happened.
//
// win32_display_adapter/win32_window_adapter are compiled a SECOND
// time directly into this executable's own object set (tests/
// CMakeLists.txt), the same technique win32_display_connect_test.cpp
// and win32_seat_translation_test.cpp already use for their own
// adapters: neither has GLINTFX_API (GODS_LAWS.md GL-19, "nada e
// exportado"), so a separate executable linking only against
// glintfx::glintfx could never resolve these methods across that
// hidden-visibility boundary.

GLINTFX_TEST(sending_a_real_wm_close_sets_the_latch_and_leaves_the_window_alive) {
    glintfx::platform::win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    glintfx::platform::win32_window_adapter window;
    glintfx::platform::win32_window_desc desc{};
    desc.logical_width = 800;
    desc.logical_height = 600;
    desc.title = "glintfx win32_window_close_request_test";

    GLINTFX_CHECK(window.open(display, desc).has_value());
    GLINTFX_CHECK(window.is_open());
    GLINTFX_CHECK(!window.state().close_requested());

    // WIN-SIZE-AT-OPEN (docs/plano-w6a-janela.md, achado do time-lead
    // 06/09/2026): window_parity_test.cpp measured logical_size() as
    // 0x0 right after a successful open() on the real windows-latest
    // runner - the request was never actually read back from the
    // system. This is the check that would have caught it here, one
    // layer down from the public API: open()'s own synchronous
    // GetClientRect() read (window_adapter.cpp) must have already
    // seeded m_state before returning, so logical_size() reports the
    // real client area the just-created window has - the SAME 800x600
    // this fixture asked for, never a leftover 0x0 default.
    const glintfx::platform::window_size logical = window.state().logical_size();
    GLINTFX_CHECK(logical.width == 800);
    GLINTFX_CHECK(logical.height == 600);

    // Measured, never asserted (this project's own convention,
    // seat_test.cpp's own header comment): size_messages_before_open_
    // returns() (window_adapter.hpp's own header comment) settles
    // whether display_adapter.cpp's own window_proc comment - "the
    // first WM_SIZE arrives DURING CreateWindowExW" - is a fact this
    // real windows-latest runner actually exhibits, or an unverified
    // assumption Microsoft's own docs never promised. This is the ONLY
    // fixture in this project that opens a real (non-message-only)
    // window through win32_window_adapter, so it is the only place this
    // number can ever be measured.
    (void)std::fprintf(stdout,
                       "win32_window_close_request_test: %u WM_SIZE message(s) arrived during "
                       "CreateWindowExW (measured, not asserted)\n",
                       window.size_messages_before_open_returns());
    // MEASURED-COLLECTOR (tests/tools/collect_measured.py): the same
    // number above, in the ONE fixed shape that script's own header
    // comment documents - a separate line, own line, so a script never
    // has to parse it back out of the sentence meant for a human.
    (void)std::fprintf(stdout,
                       "MEASURED win32_window_close_request_test.wm_size_during_create=%u\n",
                       window.size_messages_before_open_returns());

    // SendMessageW dispatches SYNCHRONOUSLY, on the calling thread,
    // straight into the window's own wndproc (display_adapter.cpp's
    // own shared, class-level window_proc, routed to win32_window_
    // adapter::handle_message() via window_message_route.hpp) - the
    // same "synthetic message, own thread, never a real user click"
    // technique tests/CMakeLists.txt's own seat_test block already
    // documents for its WM_INPUT_DEVICE_CHANGE case.
    // Not `const HWND` (clang-tidy misc-misplaced-const, the same
    // gemeo found and fixed in src/platform/win32/wgl_extension_
    // loader.cpp: HWND is itself a pointer typedef, so `const HWND`
    // qualifies the pointer, not the pointee) - matches every other
    // HWND local in this suite (e.g. wgl_context_adapter.cpp's own
    // `HWND hwnd = window.native_handle();`).
    HWND handle = window.native_handle();
    ::SendMessageW(handle, WM_CLOSE, 0, 0);

    GLINTFX_CHECK(window.state().close_requested());
    // THE assertion this fixture exists for: if handle_message() had
    // ever fallen through to DefWindowProcW for WM_CLOSE, the window
    // would already be destroyed here.
    GLINTFX_CHECK(::IsWindow(handle) != 0);

    // Reverse order of creation (same convention every close()/
    // destructor pair in this project already documents): the window
    // is torn down before the class-owning display, because
    // UnregisterClassW (inside display.close()) refuses while any
    // window of that class is still alive.
    window.close();
    GLINTFX_CHECK(!window.is_open());
    display.close();
    GLINTFX_CHECK(!display.is_open());
}

#endif // defined(_WIN32)
