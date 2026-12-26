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
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_message.hpp"
#include "platform/win32/window_message_route.hpp"

// win32_input_route_test.cpp - WIN-INPUT commit 1, the pure half: the message
// classification and the routing rules that need NO window (hwnd == nullptr).
// Every case runs without CreateWindowExW, so it can run where no display
// exists. The cases that need a real window are in win32_input_route_window_test.cpp
// and are proved only by the Windows CI (declared, never claimed here).

namespace {

using glintfx::platform::win32_input_route;
using glintfx::platform::win32_window_adapter;
using glintfx::platform::win32_window_message;

struct call_counter {
    int calls = 0;
};

bool count_the_call(void *context, const win32_window_message &, LRESULT &out) noexcept {
    static_cast<call_counter *>(context)->calls += 1;
    out = 0;
    return true;
}

} // namespace

GLINTFX_TEST(is_input_message_lists_keyboard_focus_and_menu_messages) {
    using glintfx::platform::is_input_message;
    GLINTFX_CHECK(is_input_message(WM_KEYDOWN));
    GLINTFX_CHECK(is_input_message(WM_KEYUP));
    GLINTFX_CHECK(is_input_message(WM_SYSKEYDOWN));
    GLINTFX_CHECK(is_input_message(WM_SYSKEYUP));
    GLINTFX_CHECK(is_input_message(WM_SETFOCUS));
    GLINTFX_CHECK(is_input_message(WM_KILLFOCUS));
    GLINTFX_CHECK(is_input_message(WM_SYSCOMMAND));
    GLINTFX_CHECK(is_input_message(WM_ENTERSIZEMOVE));
    GLINTFX_CHECK(is_input_message(WM_EXITSIZEMOVE));
    GLINTFX_CHECK(is_input_message(WM_EXITMENULOOP));
    // The window mouse messages (WIN-INPUT atom 13). No WM_*DBLCLK: the class has no CS_DBLCLKS.
    GLINTFX_CHECK(is_input_message(WM_MOUSEMOVE));
    GLINTFX_CHECK(is_input_message(WM_LBUTTONDOWN));
    GLINTFX_CHECK(is_input_message(WM_LBUTTONUP));
    GLINTFX_CHECK(is_input_message(WM_RBUTTONDOWN));
    GLINTFX_CHECK(is_input_message(WM_RBUTTONUP));
    GLINTFX_CHECK(is_input_message(WM_MBUTTONDOWN));
    GLINTFX_CHECK(is_input_message(WM_MBUTTONUP));
    GLINTFX_CHECK(is_input_message(WM_XBUTTONDOWN));
    GLINTFX_CHECK(is_input_message(WM_XBUTTONUP));
    GLINTFX_CHECK(is_input_message(WM_MOUSEWHEEL));
    GLINTFX_CHECK(is_input_message(WM_MOUSEHWHEEL));
    GLINTFX_CHECK(is_input_message(WM_MOUSELEAVE));
    GLINTFX_CHECK(is_input_message(WM_CAPTURECHANGED));
    GLINTFX_CHECK(is_input_message(WM_MOUSEACTIVATE));
}

GLINTFX_TEST(other_window_messages_are_not_input) {
    using glintfx::platform::is_input_message;
    GLINTFX_CHECK(!is_input_message(WM_SIZE));
    GLINTFX_CHECK(!is_input_message(WM_CLOSE));
    GLINTFX_CHECK(!is_input_message(WM_ACTIVATE));
    GLINTFX_CHECK(!is_input_message(WM_DPICHANGED));
    GLINTFX_CHECK(!is_input_message(WM_PAINT));
}

GLINTFX_TEST(a_window_adapter_without_a_route_does_not_consume_a_key) {
    win32_window_adapter adapter;
    LRESULT out = 1;
    const bool consumed = glintfx::platform::win32_window_adapter_route_message(
        &adapter, nullptr, WM_KEYDOWN, 0x41, 0, out);
    GLINTFX_CHECK(!consumed);
}

GLINTFX_TEST(a_null_window_never_reaches_the_input_route) {
    // No window means no mark can be checked, so the route is never called:
    // the key falls through to DefWindowProcW (the rule of win32_window_message.hpp).
    win32_window_adapter adapter;
    call_counter counter;
    adapter.set_input_route(win32_input_route{&counter, &count_the_call});
    LRESULT out = 1;
    const bool consumed = glintfx::platform::win32_window_adapter_route_message(
        &adapter, nullptr, WM_KEYDOWN, 0x41, 0, out);
    GLINTFX_CHECK(!consumed);
    GLINTFX_CHECK_EQ(counter.calls, 0);
}

GLINTFX_TEST(the_input_mark_is_a_value_no_message_can_forge_by_itself) {
    // The mark is one integer written only by open(); an unmarked window (slot 0)
    // must never read as marked.
    GLINTFX_CHECK(glintfx::platform::k_input_mark != 0);
    GLINTFX_CHECK_EQ(glintfx::platform::k_input_mark_slot, 0);
}

#endif // defined(_WIN32)
