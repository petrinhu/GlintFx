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

#include <dbt.h>

#include <array>
#include <cwchar>
#include <string>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/device_change_message.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/seat_adapter.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_message.hpp"
#include "platform/win32/window_message_route.hpp"

// win32_window_mark_test.cpp - Windows-only by mechanism (GODS_LAWS.md GL-04):
// the route for the four window messages is reached only through a window
// whose creation carried the birth record. Each case below is one barrier
// of the two that protect the shared window procedure, so one barrier cannot
// hide the other. Proved only by the Windows CI; a local run is not claimed.

namespace {

using glintfx::platform::device_change_kind;
using glintfx::platform::win32_display_adapter;
using glintfx::platform::win32_seat_adapter;
using glintfx::platform::win32_window_adapter;
using glintfx::platform::win32_window_adapter_route_message;
using glintfx::platform::win32_window_desc;

constexpr unsigned char k_canary_byte = 0xA5;
using canary_bytes = std::array<unsigned char, sizeof(win32_window_adapter)>;

// Passed as lParam of WM_DPICHANGED: that message documents lParam as a RECT*.
const RECT k_suggested_rect{0, 0, 320, 240};

struct routed_message {
    UINT msg;
    WPARAM wparam;
    LPARAM lparam;
};

// The four messages the shared window procedure hands to the route, each with
// the wParam/lParam shape its own documentation gives.
std::array<routed_message, 4> routed_messages() {
    return {{
        {WM_SIZE, SIZE_RESTORED, MAKELPARAM(320, 240)},
        {WM_CLOSE, 0, 0},
        {WM_ACTIVATE, WA_ACTIVE, 0},
        {WM_DPICHANGED, 96, reinterpret_cast<LPARAM>(&k_suggested_rect)},
    }};
}

bool all_bytes_are(const canary_bytes &bytes, unsigned char value) {
    for (const unsigned char byte : bytes) {
        if (byte != value) {
            return false;
        }
    }
    return true;
}

LONG_PTR user_data_of(HWND hwnd) { return ::GetWindowLongPtrW(hwnd, GWLP_USERDATA); }

} // namespace

// Barrier C, first half: the message-only display and seat windows are born
// with no route owner. Mutation this catches: passing `this` as lpParam again.
GLINTFX_TEST(message_only_windows_are_born_without_a_route_owner) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());
    GLINTFX_CHECK_EQ(user_data_of(display.native_handle()), 0);

    win32_seat_adapter seat;
    GLINTFX_CHECK(seat.open(display).has_value());
    GLINTFX_CHECK_EQ(user_data_of(seat.native_handle()), 0);

    seat.close();
    display.close();
}

// Barrier B, at the birth gate: a window created with a create parameter that
// is not a birth record never becomes a route owner, and the parameter is not
// written to. Mutation this catches: storing lpCreateParams unconditionally.
GLINTFX_TEST(creation_with_a_foreign_create_param_never_becomes_an_owner) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    canary_bytes canary{};
    canary.fill(k_canary_byte);
    HWND hwnd = ::CreateWindowExW(0, display.window_class_name(), L"", 0, 0, 0, 0, 0, HWND_MESSAGE,
                                  nullptr, ::GetModuleHandleW(nullptr), canary.data());
    GLINTFX_CHECK(hwnd != nullptr);
    GLINTFX_CHECK_EQ(user_data_of(hwnd), 0);
    GLINTFX_CHECK(all_bytes_are(canary, k_canary_byte));
    GLINTFX_CHECK(::DestroyWindow(hwnd) != 0);

    display.close();
}

// Barrier B, at the route: an owner slot set on a window that carries no mark
// is never converted, for any of the four messages. This is the case that
// stands with barrier C removed. Mutation this catches: a cast before the mark
// check, or a check that only looks at the owner pointer.
GLINTFX_TEST(routing_refuses_an_unmarked_window_whose_owner_slot_is_set) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    HWND plain = display.native_handle();
    canary_bytes canary{};
    canary.fill(k_canary_byte);
    // Stand-in for an owner written past the birth gate: only the mark is missing.
    ::SetWindowLongPtrW(plain, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(canary.data()));

    for (const routed_message &message : routed_messages()) {
        LRESULT out_result = 0;
        GLINTFX_CHECK(!win32_window_adapter_route_message(
            canary.data(), plain, message.msg, message.wparam, message.lparam, out_result));
    }
    GLINTFX_CHECK(all_bytes_are(canary, k_canary_byte));

    ::SetWindowLongPtrW(plain, GWLP_USERDATA, 0);
    display.close();
}

// Effect for the user: messages sent to the message-only windows leave the
// display class name intact, a real window still opens on it afterwards, and
// the class is unregistered at close().
GLINTFX_TEST(message_only_windows_ignore_the_routed_messages_and_keep_their_class) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    const auto expected = win32_display_adapter::class_name_for(&display);
    GLINTFX_CHECK(std::wcscmp(display.window_class_name(), expected.data()) == 0);
    const std::wstring class_name = display.window_class_name();

    for (const routed_message &message : routed_messages()) {
        ::SendMessageW(display.native_handle(), message.msg, message.wparam, message.lparam);
    }
    GLINTFX_CHECK(std::wcscmp(display.window_class_name(), expected.data()) == 0);

    win32_window_desc desc{};
    desc.logical_width = 320;
    desc.logical_height = 240;
    desc.title = "glintfx win32_window_mark_test";
    win32_window_adapter window;
    GLINTFX_CHECK(window.open(display, desc).has_value());
    window.close();

    display.close();

    WNDCLASSEXW info{};
    info.cbSize = sizeof(info);
    GLINTFX_CHECK(::GetClassInfoExW(::GetModuleHandleW(nullptr), class_name.c_str(), &info) == 0);
}

// Effect for the user: after WM_CLOSE sent to the seat window, that window still
// handles device change messages itself.
GLINTFX_TEST(seat_window_keeps_handling_device_change_after_a_close_message) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    win32_seat_adapter seat;
    GLINTFX_CHECK(seat.open(display).has_value());

    ::SendMessageW(seat.native_handle(), WM_CLOSE, 0, 0);

    DEV_BROADCAST_DEVICEINTERFACE_W arrival_block{};
    arrival_block.dbcc_size = sizeof(arrival_block);
    arrival_block.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
    ::SendMessageW(seat.native_handle(), WM_DEVICECHANGE, DBT_DEVICEARRIVAL,
                   reinterpret_cast<LPARAM>(&arrival_block));
    GLINTFX_CHECK(seat.last_device_change() == device_change_kind::arrival);

    seat.close();
    display.close();
}

// Regression: a marked window still arms its own one-way close request.
GLINTFX_TEST(a_marked_window_still_arms_its_own_close_request) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    win32_window_desc desc{};
    desc.logical_width = 320;
    desc.logical_height = 240;
    desc.title = "glintfx win32_window_mark_test close";
    win32_window_adapter window;
    GLINTFX_CHECK(window.open(display, desc).has_value());

    ::SendMessageW(window.native_handle(), WM_CLOSE, 0, 0);
    GLINTFX_CHECK(window.state().close_requested());

    window.close();
    display.close();
}

// Regression: after close(), nothing routes to the adapter any more.
GLINTFX_TEST(a_closed_window_routes_nothing) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    win32_window_desc desc{};
    desc.logical_width = 320;
    desc.logical_height = 240;
    desc.title = "glintfx win32_window_mark_test after close";
    win32_window_adapter window;
    GLINTFX_CHECK(window.open(display, desc).has_value());
    HWND hwnd = window.native_handle();
    window.close();

    for (const routed_message &message : routed_messages()) {
        LRESULT out_result = 0;
        GLINTFX_CHECK(!win32_window_adapter_route_message(
            &window, hwnd, message.msg, message.wparam, message.lparam, out_result));
    }

    display.close();
}

#endif // defined(_WIN32)
