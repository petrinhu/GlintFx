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
#include "platform/win32/key_state_reader.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_input.hpp"
#include <glintfx/platform/input/physical_key.hpp>

// window_input_window_test.cpp - WIN-INPUT atom 8, the M case. It needs a real window, so
// only the Windows CI proves it; a local run is never claimed.
//
// THE ORDER OF THE REAL PATH (checked by reading the code, not by running it):
//   1. win32_window_adapter::open() creates the window WITHOUT WS_VISIBLE
//      (src/platform/win32/window_adapter.cpp, the CreateWindowExW call);
//   2. the route is set on that window by its owner (window_input::route() handed to
//      win32_window_adapter::set_input_route, src/platform/win32/window_adapter.hpp);
//   3. the window is shown on its first present: ShowWindow(SW_SHOW)
//      (src/platform/win32/first_present_map.cpp), and focus can come from there.
// A route set AFTER the window already has focus (a window shown and focused before its owner
// attached the route) would lose WM_SETFOCUS: this test covers that order.

namespace {

using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::platform::key_state_reader;
using glintfx::platform::keyboard_sources;
using glintfx::platform::win32_display_adapter;
using glintfx::platform::win32_window_adapter;
using glintfx::platform::win32_window_desc;
using glintfx::platform::window_input;

struct no_keys {
    bool down[256]{};
};

// NOLINTNEXTLINE(misc-const-correctness) reason: route callbacks take void*, not const
bool nothing_down(void *context, int virtual_key) noexcept {
    const auto *keys = static_cast<const no_keys *>(context);
    return virtual_key >= 0 && virtual_key < 256 && keys->down[virtual_key];
}

UINT no_map(UINT, UINT) noexcept { return 0; }
bool no_next(HWND, MSG &) noexcept { return false; }
LONG no_time() noexcept { return 0; }

} // namespace

GLINTFX_TEST(the_route_set_after_the_focus_still_reports_it) {
    win32_display_adapter display;
    GLINTFX_CHECK(display.open().has_value());

    win32_window_desc desc{};
    desc.logical_width = 320;
    desc.logical_height = 240;
    desc.title = "glintfx win32_input_window_test focus";
    win32_window_adapter window;
    GLINTFX_CHECK(window.open(display, desc).has_value());

    // The window gets the focus before its owner attaches the route (the WM_SETFOCUS goes by).
    ::SetFocus(window.native_handle());

    no_keys keys{};
    const key_state_reader reader{&keys, &nothing_down};
    window_input input{keyboard_sources{reader, &no_map, &no_next, &no_time}};
    window.set_input_route(input.route());
    input.attach(window.native_handle(), gltfx_time_point{});
    input.close_step(gltfx_time_point{});

    GLINTFX_CHECK(input.step().has_focus());

    window.close();
    display.close();
}

#endif // defined(_WIN32)
