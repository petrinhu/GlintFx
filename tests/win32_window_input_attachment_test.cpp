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

#include <cstdint>
#include <span>

#include <glintfx/core/time.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/display_adapter.hpp"
#include "platform/win32/system_keyboard_sources.hpp"
#include "platform/win32/window_adapter.hpp"
#include "platform/win32/window_input_attachment.hpp"
#include "platform/window/display_impl.hpp"

// The Windows half of atom 7: the keyboard sources, the system's button count, and the link of
// a real window to its input. The window is never shown, so the focus and the keys come as
// messages sent to it, which the window procedure hands to the route.

using glintfx::display_impl;
using glintfx::gltfx_input_event;
using glintfx::gltfx_input_event_kind;
using glintfx::gltfx_now;
using glintfx::gltfx_physical_key;
using glintfx::platform::attach_window_input;
using glintfx::platform::detach_window_input;
using glintfx::platform::keyboard_sources;
using glintfx::platform::make_window_input;
using glintfx::platform::system_keyboard_sources;
using glintfx::platform::system_mouse_button_count;
using glintfx::platform::win32_display_adapter;
using glintfx::platform::win32_window_adapter;
using glintfx::platform::win32_window_desc;
using glintfx::platform::window_input;

namespace {

// A real window of this process. Its own display is opened and closed with it.
struct live_window {
    live_window() {
        win32_window_desc desc{};
        desc.logical_width = 320;
        desc.logical_height = 240;
        desc.title = "glintfx win32_window_input_attachment_test";
        ready = display.open().has_value() && window.open(display, desc).has_value();
    }
    ~live_window() {
        window.close();
        display.close();
    }
    live_window(const live_window &) = delete;
    live_window &operator=(const live_window &) = delete;
    live_window(live_window &&) = delete;
    live_window &operator=(live_window &&) = delete;

    win32_display_adapter display;
    win32_window_adapter window;
    bool ready = false;
};

// Sends the focus gain and the Enter press to the window, straight through the window procedure.
void send_focus_and_enter(win32_window_adapter &target) {
    static_cast<void>(::SendMessageW(target.native_handle(), WM_SETFOCUS, 0, 0));
    static_cast<void>(::SendMessageW(target.native_handle(), WM_KEYDOWN, VK_RETURN, 0));
}

bool step_has(std::span<const gltfx_input_event> events, gltfx_input_event_kind kind,
              gltfx_physical_key key) {
    for (const gltfx_input_event &event : events) {
        if (event.kind == kind &&
            (kind != gltfx_input_event_kind::key_pressed || event.physical_key == key)) {
            return true;
        }
    }
    return false;
}

} // namespace

GLINTFX_TEST(the_button_count_is_the_one_of_the_system) {
    const auto count = system_mouse_button_count();
    GLINTFX_CHECK(count.has_value());
    GLINTFX_CHECK(count.value() ==
                  static_cast<std::uint32_t>(::GetSystemMetrics(SM_CMOUSEBUTTONS)));
}

GLINTFX_TEST(the_system_keyboard_sources_map_a_scan_code_to_its_key) {
    const keyboard_sources sources = system_keyboard_sources();
    GLINTFX_CHECK(sources.map != nullptr);
    GLINTFX_CHECK(sources.map(0x1C, MAPVK_VSC_TO_VK) == static_cast<UINT>(VK_RETURN));
}

GLINTFX_TEST(the_system_keyboard_sources_are_all_wired) {
    const keyboard_sources sources = system_keyboard_sources();
    GLINTFX_CHECK(sources.keys.is_down_fn != nullptr);
    GLINTFX_CHECK(sources.next_key_message != nullptr);
    GLINTFX_CHECK(sources.message_time != nullptr);
}

// Sabotage that turns this red: attach_window_input that does not set the route. Then the
// messages never reach the step and neither event is listed.
GLINTFX_TEST(a_window_attached_reports_its_focus_and_keys_in_its_step) {
    live_window live;
    GLINTFX_CHECK(live.ready);
    display_impl display{};
    window_input input = make_window_input(live.window);
    GLINTFX_CHECK(attach_window_input(display, live.window, input, 1));

    send_focus_and_enter(live.window);
    input.close_step(gltfx_now());

    GLINTFX_CHECK(step_has(input.step().events(), gltfx_input_event_kind::focus_gained,
                           gltfx_physical_key::unknown));
    GLINTFX_CHECK(step_has(input.step().events(), gltfx_input_event_kind::key_pressed,
                           gltfx_physical_key::enter_key));
}

// Sabotage that turns this red: detach_window_input that leaves the route in place. Then the
// same messages still reach the step and the list is not empty.
GLINTFX_TEST(a_window_detached_reports_nothing_in_its_step) {
    live_window live;
    GLINTFX_CHECK(live.ready);
    display_impl display{};
    window_input input = make_window_input(live.window);
    GLINTFX_CHECK(attach_window_input(display, live.window, input, 1));
    detach_window_input(display, live.window);

    send_focus_and_enter(live.window);
    input.close_step(gltfx_now());

    GLINTFX_CHECK(input.step().events().empty());
}

#endif // defined(_WIN32)
