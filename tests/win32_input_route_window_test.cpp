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

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_message.hpp"
#include "platform/win32/window_message_route.hpp"

// win32_input_route_window_test.cpp - WIN-INPUT commit 1, the window half (M
// cases). These create a real window, so they need a display. They are proved
// only by the Windows CI; a local run here is not evidence and is never claimed.

namespace {

using glintfx::platform::win32_display_adapter;
using glintfx::platform::win32_input_route;
using glintfx::platform::win32_window_adapter;
using glintfx::platform::win32_window_desc;
using glintfx::platform::win32_window_message;

struct key_counter {
    int calls = 0;
    UINT last_msg = 0;
};

bool count_key(void *context, const win32_window_message &message, LRESULT &out) noexcept {
    auto *counter = static_cast<key_counter *>(context);
    counter->calls += 1;
    counter->last_msg = message.msg;
    out = 0;
    return true;
}

} // namespace

GLINTFX_TEST(an_opened_window_routes_its_key_messages_to_its_input_route) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    win32_window_desc desc{};
    desc.logical_width = 320;
    desc.logical_height = 240;
    desc.title = "glintfx win32_input_route_window_test";
    win32_window_adapter window;
    GLINTFX_CHECK(window.open(display, desc).has_value());

    key_counter counter;
    window.set_input_route(win32_input_route{&counter, &count_key});
    // SendMessageW to a window of this thread runs the window procedure now,
    // synchronously, so no message loop is needed to observe the route.
    ::SendMessageW(window.native_handle(), WM_KEYDOWN, 0x41, 0);

    GLINTFX_CHECK_EQ(counter.calls, 1);
    GLINTFX_CHECK_EQ(counter.last_msg, static_cast<UINT>(WM_KEYDOWN));

    window.close();
    display.close();
}

GLINTFX_TEST(close_clears_the_route_before_the_window_is_destroyed) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    win32_window_desc desc{};
    desc.logical_width = 320;
    desc.logical_height = 240;
    desc.title = "glintfx win32_input_route_window_test close";
    win32_window_adapter window;
    GLINTFX_CHECK(window.open(display, desc).has_value());

    key_counter counter;
    window.set_input_route(win32_input_route{&counter, &count_key});
    window.close();

    // close() dropped the route, so nothing it held is reachable any more, and
    // DestroyWindow's WM_KILLFOCUS cannot reach a route that is already gone.
    LRESULT out = 1;
    GLINTFX_CHECK(!window.handle_input_message(nullptr, WM_KEYDOWN, 0x41, 0, out));
    GLINTFX_CHECK_EQ(counter.calls, 0);

    display.close();
}

GLINTFX_TEST(activation_gives_the_window_keyboard_focus) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    win32_window_desc desc{};
    desc.logical_width = 320;
    desc.logical_height = 240;
    desc.title = "glintfx win32_input_route_window_test focus";
    win32_window_adapter window;
    GLINTFX_CHECK(window.open(display, desc).has_value());

    HWND hwnd = window.native_handle();
    ::SetFocus(nullptr);
    ::SendMessageW(hwnd, WM_ACTIVATE, MAKEWPARAM(WA_ACTIVE, 0), 0);

    // WIN-INPUT §1.1: WM_ACTIVATE gives the keyboard focus, as DefWindowProcW
    // would have done before this route answered WM_ACTIVATE itself.
    GLINTFX_CHECK(::GetFocus() == hwnd);

    window.close();
    display.close();
}

#endif // defined(_WIN32)
