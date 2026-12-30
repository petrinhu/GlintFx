// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_step.hpp"
#include "platform/win32/window_input.hpp"
#include "platform/win32/window_mouse.hpp"

// Proof level: M. Each test makes real hidden windows and sends the messages through the window
// procedure, which hands them to window_mouse::handle. Capture and leave are the system's own.
// The window is hidden and the test takes no focus, so no key or pointer of the live session is
// touched. These tests run in CI only (GL-09): here they are compiled and linked with /WX.

using glintfx::gltfx_mouse_button;
using glintfx::gltfx_time_point;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::input_step;
using glintfx::platform::window_mouse;

namespace {

window_mouse *g_mouse = nullptr;

LRESULT CALLBACK route_proc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (g_mouse != nullptr) {
        glintfx::platform::win32_window_message message;
        message.hwnd = window;
        message.msg = msg;
        message.wparam = wparam;
        message.lparam = lparam;
        message.dpi = 96;
        LRESULT out = 0;
        if (g_mouse->handle(message, out, gltfx_time_point{})) {
            return out;
        }
    }
    return DefWindowProcW(window, msg, wparam, lparam);
}

const wchar_t *const k_class_name = L"GlintFxWindowMouseTest";

bool register_class() noexcept {
    WNDCLASSEXW cls{};
    cls.cbSize = sizeof(cls);
    cls.lpfnWndProc = &route_proc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = k_class_name;
    return RegisterClassExW(&cls) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

// A hidden window: never shown, never activated, so no focus of the session moves to it.
struct hidden_window {
    HWND handle = nullptr;
    hidden_window() {
        if (register_class()) {
            handle = CreateWindowExW(0, k_class_name, L"", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200,
                                     nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        }
    }
    ~hidden_window() {
        if (handle != nullptr) {
            static_cast<void>(DestroyWindow(handle));
        }
    }
    hidden_window(const hidden_window &) = delete;
    hidden_window &operator=(const hidden_window &) = delete;
};

// Routes the window procedure to one window_mouse for the life of the guard.
struct route_guard {
    explicit route_guard(window_mouse &mouse) noexcept { g_mouse = &mouse; }
    ~route_guard() { g_mouse = nullptr; }
    route_guard(const route_guard &) = delete;
    route_guard &operator=(const route_guard &) = delete;
};

LPARAM at(int x, int y) noexcept {
    return MAKELPARAM(static_cast<WORD>(static_cast<short>(x)),
                      static_cast<WORD>(static_cast<short>(y)));
}

} // namespace

GLINTFX_TEST(capture_is_taken_on_the_first_button_and_given_back_on_the_last) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    GLINTFX_CHECK(GetCapture() == window.handle);
    static_cast<void>(SendMessageW(window.handle, WM_RBUTTONDOWN, 0, at(10, 10)));
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONUP, 0, at(10, 10)));
    GLINTFX_CHECK(GetCapture() == window.handle);
    static_cast<void>(SendMessageW(window.handle, WM_RBUTTONUP, 0, at(10, 10)));
    GLINTFX_CHECK(GetCapture() != window.handle);
}

GLINTFX_TEST(a_side_button_answers_true) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    const WPARAM side = static_cast<WPARAM>(XBUTTON1) << 16U;
    GLINTFX_CHECK(SendMessageW(window.handle, WM_XBUTTONDOWN, side, at(10, 10)) == TRUE);
    GLINTFX_CHECK(SendMessageW(window.handle, WM_XBUTTONUP, side, at(10, 10)) == TRUE);
}

GLINTFX_TEST(a_click_on_the_title_bar_keeps_the_system_answer) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    glintfx::platform::win32_window_message message;
    message.hwnd = window.handle;
    message.msg = WM_NCLBUTTONDOWN;
    message.wparam = HTCAPTION;
    message.lparam = at(10, 10);
    LRESULT out = 123;
    GLINTFX_CHECK(!mouse.handle(message, out, gltfx_time_point{}));
    GLINTFX_CHECK(out == 123);
    GLINTFX_CHECK(GetCapture() != window.handle);
}

GLINTFX_TEST(losing_the_capture_to_another_window_cancels_the_buttons) {
    const hidden_window window;
    const hidden_window other;
    GLINTFX_CHECK(window.handle != nullptr && other.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    GLINTFX_CHECK(GetCapture() == window.handle);
    // Another window of this thread takes the capture: the system sends WM_CAPTURECHANGED here.
    static_cast<void>(SetCapture(other.handle));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(step.button_canceled_releases(gltfx_mouse_button::left) == 1);
    GLINTFX_CHECK(!step.button_is_down(gltfx_mouse_button::left));
    static_cast<void>(ReleaseCapture());
}

GLINTFX_TEST(our_own_release_of_the_capture_cancels_nothing) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    // Our own release gives the capture back: WM_CAPTURECHANGED arrives with no button down.
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONUP, 0, at(10, 10)));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(step.button_canceled_releases(gltfx_mouse_button::left) == 0);
}

GLINTFX_TEST(losing_the_focus_with_a_button_down_cancels_it_before_focus_lost) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    mouse.focus_lost(window.handle, gltfx_time_point{});
    input_fact focus{};
    focus.kind = input_fact_kind::focus_lost;
    focus.received_at = gltfx_time_point{};
    step.apply(focus);
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(step.button_canceled_releases(gltfx_mouse_button::left) == 1);
    GLINTFX_CHECK(!step.button_is_down(gltfx_mouse_button::left));
    static_cast<void>(ReleaseCapture());
}

GLINTFX_TEST(cancelling_a_drag_outside_the_window_delivers_mouse_left) {
    const hidden_window window;
    const hidden_window other;
    GLINTFX_CHECK(window.handle != nullptr && other.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    // The drag leaves the client area; the capture still reports the moves.
    static_cast<void>(SendMessageW(window.handle, WM_MOUSEMOVE, 0, at(-50, -50)));
    static_cast<void>(SetCapture(other.handle));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(!step.mouse_is_inside_window());
    GLINTFX_CHECK(!step.button_is_down(gltfx_mouse_button::left));
    static_cast<void>(ReleaseCapture());
}

GLINTFX_TEST(mouse_entered_carries_the_position_of_the_entry) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_MOUSEMOVE, 0, at(10, 10)));
    static_cast<void>(SendMessageW(window.handle, WM_MOUSELEAVE, 0, 0));
    // Back at the same position: moved_to drops it, so the entry must carry the position itself.
    static_cast<void>(SendMessageW(window.handle, WM_MOUSEMOVE, 0, at(10, 10)));
    step.close(gltfx_time_point{});
    bool found_entry = false;
    for (const auto &event : step.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_entered) {
            found_entry = true;
            GLINTFX_CHECK(event.mouse_pixel_position.x == 10.0F);
            GLINTFX_CHECK(event.mouse_pixel_position.y == 10.0F);
        }
    }
    GLINTFX_CHECK(found_entry);
}

namespace {

// Position of the first event of the kind in the closed step, or -1.
int position_of(const input_step &step, glintfx::gltfx_input_event_kind kind) noexcept {
    int index = 0;
    for (const auto &event : step.events()) {
        if (event.kind == kind) {
            return index;
        }
        ++index;
    }
    return -1;
}

int count_of(const input_step &step, glintfx::gltfx_input_event_kind kind) noexcept {
    int count = 0;
    for (const auto &event : step.events()) {
        if (event.kind == kind) {
            ++count;
        }
    }
    return count;
}

// Removes every WM_MOUSELEAVE the system has already queued for the window, without waiting, and
// returns how many there were. The system posts the notice during TrackMouseEvent when the pointer
// is not over the window; a hidden window never has the pointer over it.
int drain_leave_notices(HWND window) noexcept {
    int drained = 0;
    MSG msg{};
    while (PeekMessageW(&msg, window, WM_MOUSELEAVE, WM_MOUSELEAVE, PM_REMOVE) != 0) {
        ++drained;
    }
    return drained;
}

} // namespace

GLINTFX_TEST(losing_the_focus_with_a_button_down_gives_the_capture_back) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    GLINTFX_CHECK(GetCapture() == window.handle);
    input_fact focus{};
    focus.kind = input_fact_kind::focus_lost;
    focus.received_at = gltfx_time_point{};
    step.apply(focus);
    mouse.focus_lost(window.handle, gltfx_time_point{});
    GLINTFX_CHECK(GetCapture() != window.handle);
}

GLINTFX_TEST(a_last_release_inside_rearms_the_leave_notice) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    // The first entry armed a notice, and the system already posted it: a hidden window is never
    // under the pointer, so TrackMouseEvent answers WM_MOUSELEAVE at once. Drain it before the
    // release, so that only the notice armed by the release can be seen below.
    drain_leave_notices(window.handle);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONUP, 0, at(10, 10)));
    // The release armed the notice again. Its arrival is the proof of the rearm: no call to
    // TrackMouseEvent, no notice. It does not depend on where the real pointer is.
    GLINTFX_CHECK(drain_leave_notices(window.handle) == 1);
}

GLINTFX_TEST(a_click_at_a_new_place_moves_there_first) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_MOUSEMOVE, 0, at(10, 10)));
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(50, 60)));
    step.close(gltfx_time_point{});
    const int moved = position_of(step, glintfx::gltfx_input_event_kind::mouse_moved);
    const int pressed = position_of(step, glintfx::gltfx_input_event_kind::mouse_button_pressed);
    GLINTFX_CHECK(moved >= 0 && pressed > moved);
    for (const auto &event : step.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_moved) {
            GLINTFX_CHECK(event.mouse_pixel_position.x == 50.0F);
            GLINTFX_CHECK(event.mouse_pixel_position.y == 60.0F);
        }
    }
}

GLINTFX_TEST(entering_delivers_no_move_for_the_same_place) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_MOUSEMOVE, 0, at(10, 10)));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(count_of(step, glintfx::gltfx_input_event_kind::mouse_entered) == 1);
    GLINTFX_CHECK(count_of(step, glintfx::gltfx_input_event_kind::mouse_moved) == 0);
}

GLINTFX_TEST(mouse_activate_on_the_client_answers_ma_activate) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    const LPARAM client = MAKELPARAM(HTCLIENT, WM_LBUTTONDOWN);
    GLINTFX_CHECK(SendMessageW(window.handle, WM_MOUSEACTIVATE,
                               reinterpret_cast<WPARAM>(window.handle), client) == MA_ACTIVATE);
    const LPARAM frame = MAKELPARAM(HTCAPTION, WM_LBUTTONDOWN);
    glintfx::platform::win32_window_message message;
    message.hwnd = window.handle;
    message.msg = WM_MOUSEACTIVATE;
    message.lparam = frame;
    LRESULT out = 77;
    GLINTFX_CHECK(!mouse.handle(message, out, gltfx_time_point{}));
    GLINTFX_CHECK(out == 77);
}

GLINTFX_TEST(a_click_that_enters_the_window_gives_no_code_to_the_entry) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    step.close(gltfx_time_point{});
    const int entered = position_of(step, glintfx::gltfx_input_event_kind::mouse_entered);
    GLINTFX_CHECK(entered == 0);
    for (const auto &event : step.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_entered) {
            GLINTFX_CHECK(event.native_code == 0U);
        }
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_button_pressed) {
            GLINTFX_CHECK(event.native_code == static_cast<std::uint32_t>(VK_LBUTTON));
        }
    }
}

namespace {

// A window whose procedure hands every message to the window input's route, as the adapter does.
glintfx::platform::win32_input_route g_input_route{};

LRESULT CALLBACK input_route_proc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (g_input_route.handle != nullptr) {
        glintfx::platform::win32_window_message message;
        message.hwnd = window;
        message.msg = msg;
        message.wparam = wparam;
        message.lparam = lparam;
        message.dpi = 96;
        LRESULT out = 0;
        if (g_input_route.handle(g_input_route.context, message, out)) {
            return out;
        }
    }
    return DefWindowProcW(window, msg, wparam, lparam);
}

const wchar_t *const k_input_class_name = L"GlintFxWindowInputRouteTest";

} // namespace

GLINTFX_TEST(a_mouse_move_reaches_the_step) {
    WNDCLASSEXW cls{};
    cls.cbSize = sizeof(cls);
    cls.lpfnWndProc = &input_route_proc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = k_input_class_name;
    static_cast<void>(RegisterClassExW(&cls));
    HWND window = CreateWindowExW(0, k_input_class_name, L"", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200,
                                  nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    GLINTFX_CHECK(window != nullptr);
    if (window == nullptr) {
        return;
    }
    glintfx::platform::keyboard_sources sources{};
    sources.keys = glintfx::platform::system_key_state_reader();
    glintfx::platform::window_input input(sources);
    g_input_route = input.route();
    static_cast<void>(SendMessageW(window, WM_MOUSEMOVE, 0, at(10, 10)));
    input.close_step(gltfx_time_point{});
    GLINTFX_CHECK(count_of(input.step(), glintfx::gltfx_input_event_kind::mouse_entered) == 1);
    g_input_route = glintfx::platform::win32_input_route{};
    static_cast<void>(DestroyWindow(window));
}

GLINTFX_TEST(the_exit_after_losing_the_focus_carries_its_time) {
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    static_cast<void>(SendMessageW(window.handle, WM_MOUSEMOVE, 0, at(-50, -50)));
    const gltfx_time_point when{4242};
    mouse.focus_lost(window.handle, when);
    step.close(gltfx_time_point{});
    bool found_exit = false;
    for (const auto &event : step.events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_exited) {
            found_exit = true;
            GLINTFX_CHECK(event.received_at.ticks == 4242);
        }
    }
    GLINTFX_CHECK(found_exit);
    static_cast<void>(ReleaseCapture());
}

GLINTFX_TEST(a_side_button_through_the_window_answers_true) {
    WNDCLASSEXW cls{};
    cls.cbSize = sizeof(cls);
    cls.lpfnWndProc = &input_route_proc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = k_input_class_name;
    static_cast<void>(RegisterClassExW(&cls));
    HWND window = CreateWindowExW(0, k_input_class_name, L"", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200,
                                  nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    GLINTFX_CHECK(window != nullptr);
    if (window == nullptr) {
        return;
    }
    glintfx::platform::keyboard_sources sources{};
    sources.keys = glintfx::platform::system_key_state_reader();
    glintfx::platform::window_input input(sources);
    g_input_route = input.route();
    const WPARAM side = static_cast<WPARAM>(XBUTTON2) << 16U;
    GLINTFX_CHECK(SendMessageW(window, WM_XBUTTONDOWN, side, at(10, 10)) == TRUE);
    GLINTFX_CHECK(SendMessageW(window, WM_XBUTTONUP, side, at(10, 10)) == TRUE);
    g_input_route = glintfx::platform::win32_input_route{};
    static_cast<void>(DestroyWindow(window));
}

GLINTFX_TEST(losing_the_focus_lists_the_canceled_release_before_focus_lost_and_the_exit) {
    WNDCLASSEXW cls{};
    cls.cbSize = sizeof(cls);
    cls.lpfnWndProc = &input_route_proc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = k_input_class_name;
    static_cast<void>(RegisterClassExW(&cls));
    HWND window = CreateWindowExW(0, k_input_class_name, L"", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200,
                                  nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    GLINTFX_CHECK(window != nullptr);
    if (window == nullptr) {
        return;
    }
    glintfx::platform::keyboard_sources sources{};
    sources.keys = glintfx::platform::system_key_state_reader();
    glintfx::platform::window_input input(sources);
    g_input_route = input.route();
    static_cast<void>(SendMessageW(window, WM_SETFOCUS, 0, 0));
    static_cast<void>(SendMessageW(window, WM_LBUTTONDOWN, 0, at(10, 10)));
    static_cast<void>(SendMessageW(window, WM_MOUSEMOVE, 0, at(-50, -50)));
    static_cast<void>(SendMessageW(window, WM_KILLFOCUS, 0, 0));
    input.close_step(gltfx_time_point{});
    int released = -1;
    int lost = -1;
    int exited = -1;
    int index = 0;
    for (const auto &event : input.step().events()) {
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_button_released && released < 0) {
            released = index;
        }
        if (event.kind == glintfx::gltfx_input_event_kind::focus_lost) {
            lost = index;
        }
        if (event.kind == glintfx::gltfx_input_event_kind::mouse_exited) {
            exited = index;
        }
        ++index;
    }
    GLINTFX_CHECK(released >= 0 && lost > released);
    GLINTFX_CHECK(exited > lost);
    // The exit carries the same clock reading as the focus loss: one read per message (route).
    glintfx::gltfx_time_point lost_at{};
    glintfx::gltfx_time_point exited_at{};
    index = 0;
    for (const auto &event : input.step().events()) {
        if (index == lost) {
            lost_at = event.received_at;
        }
        if (index == exited) {
            exited_at = event.received_at;
        }
        ++index;
    }
    GLINTFX_CHECK(exited_at.ticks == lost_at.ticks);
    g_input_route = glintfx::platform::win32_input_route{};
    static_cast<void>(DestroyWindow(window));
}

GLINTFX_TEST(a_drag_pressed_inside_and_moved_to_negative_stays_inside_until_release) {
    // T3 (I9): the button goes down inside, the mouse moves to (-50, -50) with the button held.
    // The window still owns the drag: the mouse stays inside, the button is down, the position is
    // negative, and no exit is listed until the release.
    const hidden_window window;
    GLINTFX_CHECK(window.handle != nullptr);
    input_step step;
    window_mouse mouse(step);
    const route_guard route(mouse);
    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONDOWN, 0, at(10, 10)));
    static_cast<void>(SendMessageW(window.handle, WM_MOUSEMOVE, 0, at(-50, -50)));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(step.mouse_is_inside_window());
    GLINTFX_CHECK(step.button_is_down(gltfx_mouse_button::left));
    GLINTFX_CHECK_EQ(step.mouse_pixel_position().x, -50.0F);
    GLINTFX_CHECK_EQ(step.mouse_pixel_position().y, -50.0F);
    GLINTFX_CHECK_EQ(count_of(step, glintfx::gltfx_input_event_kind::mouse_exited), 0);

    static_cast<void>(SendMessageW(window.handle, WM_LBUTTONUP, 0, at(-50, -50)));
    step.close(gltfx_time_point{});
    GLINTFX_CHECK(!step.button_is_down(gltfx_mouse_button::left));
    GLINTFX_CHECK_EQ(step.button_releases(gltfx_mouse_button::left), 1U);
    const int released = position_of(step, glintfx::gltfx_input_event_kind::mouse_button_released);
    const int exited = position_of(step, glintfx::gltfx_input_event_kind::mouse_exited);
    GLINTFX_CHECK(released >= 0);
    GLINTFX_CHECK(exited < 0 || exited > released);
}
