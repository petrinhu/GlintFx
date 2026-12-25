// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/window_mouse.hpp"

#if defined(_WIN32)

#include "platform/win32/pointer_message.hpp"

namespace glintfx::platform {

namespace {

POINT point_of_lparam(LPARAM lparam) noexcept {
    // Mouse coordinates are signed 16-bit values packed in lparam.
    POINT point{};
    point.x = static_cast<LONG>(static_cast<short>(LOWORD(lparam)));
    point.y = static_cast<LONG>(static_cast<short>(HIWORD(lparam)));
    return point;
}

bool is_side_button(gltfx_mouse_button button) noexcept {
    return button == gltfx_mouse_button::side_1 || button == gltfx_mouse_button::side_2;
}

// True when the client point is inside the window's client area, measured now.
bool inside_client(HWND window, POINT point) noexcept {
    RECT client{};
    if (GetClientRect(window, &client) == 0) {
        return false;
    }
    return point.x >= 0 && point.y >= 0 && point.x < client.right && point.y < client.bottom;
}

// Asks the system to report the next WM_MOUSELEAVE for this window. The request is one-shot:
// the system sends the notice once, so it is armed again whenever the pointer is inside.
void arm_leave_notice(HWND window) noexcept {
    TRACKMOUSEEVENT request{};
    request.cbSize = sizeof(request);
    request.dwFlags = TME_LEAVE;
    request.hwndTrack = window;
    static_cast<void>(TrackMouseEvent(&request));
}

} // namespace

window_mouse::window_mouse(input_step &step) noexcept : m_step(step) {}

bool window_mouse::handle(const win32_window_message &message, LRESULT &out,
                          gltfx_time_point now) noexcept {
    m_last_dpi = message.dpi;
    switch (message.msg) {
    case WM_MOUSEACTIVATE:
        return handle_activate(message, out);
    case WM_MOUSEMOVE:
        return handle_move(message, out, now);
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_XBUTTONDOWN:
        return handle_button(message, out, now);
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
    case WM_XBUTTONUP:
        return handle_button_up(message, out, now);
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
        return handle_wheel(message, out, now);
    case WM_MOUSELEAVE:
        return handle_leave(message, out, now);
    case WM_CAPTURECHANGED:
        return handle_capture_changed(message, now);
    default:
        return false;
    }
}

bool window_mouse::handle_activate(const win32_window_message &message, LRESULT &out) noexcept {
    // A click on the client area activates the window and is delivered to it. The frame, the
    // title bar and the rest keep the system's answer.
    if (LOWORD(message.lparam) != HTCLIENT) {
        return false;
    }
    out = MA_ACTIVATE;
    return true;
}

bool window_mouse::handle_move(const win32_window_message &message, LRESULT &out,
                               gltfx_time_point now) noexcept {
    m_last_point = point_of_lparam(message.lparam);
    const auto pixel = pixel_position_of(m_last_point);
    enter_if_outside(message, pixel, now);
    deliver_move_if_new(message, pixel, now);
    out = 0;
    return true;
}

bool window_mouse::handle_wheel(const win32_window_message &message, LRESULT &out,
                                gltfx_time_point now) noexcept {
    // The wheel reports screen coordinates; the input step wants client pixels. A wheel from
    // outside the window does not enter it.
    POINT point = point_of_lparam(message.lparam);
    if (ScreenToClient(message.hwnd, &point) == 0) {
        return false;
    }
    m_last_point = point;
    deliver(input_fact_kind::wheel_scrolled, gltfx_mouse_button::none,
            {message, pixel_position_of(point), now});
    out = 0;
    return true;
}

bool window_mouse::handle_leave(const win32_window_message &message, LRESULT &out,
                                gltfx_time_point now) noexcept {
    if (m_presence.leave(m_capture.any_button_down())) {
        deliver(input_fact_kind::mouse_left, gltfx_mouse_button::none,
                {message, pixel_position_of(m_last_point), now});
    }
    out = 0;
    return true;
}

bool window_mouse::handle_capture_changed(const win32_window_message &message,
                                          gltfx_time_point now) noexcept {
    // Our own release gives the capture back with no button down: nothing is canceled. A
    // capture taken by another window while a button is still down cancels the buttons, and
    // if the pointer is outside, the leave is delivered as the last button comes up.
    if (m_capture.any_button_down()) {
        static_cast<void>(m_capture.cancel_all());
        deliver(input_fact_kind::mouse_capture_lost, gltfx_mouse_button::none,
                {message, pixel_position_of(m_last_point), now});
        if (m_presence.last_button_released(inside_client(message.hwnd, m_last_point))) {
            deliver(input_fact_kind::mouse_left, gltfx_mouse_button::none,
                    {message, pixel_position_of(m_last_point), now});
        }
    }
    return false;
}

void window_mouse::focus_lost(HWND window, gltfx_time_point now) noexcept {
    // Called after the focus-lost fact: the input step has canceled the held buttons already.
    if (!m_capture.cancel_all()) {
        return;
    }
    // A button was holding the capture: give it back, so no other window of the program stays
    // without the mouse until the next click (rule 13).
    static_cast<void>(ReleaseCapture());
    win32_window_message message;
    message.hwnd = window;
    message.dpi = m_last_dpi;
    if (m_presence.last_button_released(inside_client(window, m_last_point))) {
        deliver(input_fact_kind::mouse_left, gltfx_mouse_button::none,
                {message, pixel_position_of(m_last_point), now});
    }
}

void window_mouse::deliver(input_fact_kind kind, gltfx_mouse_button button,
                           const mouse_reading &reading) noexcept {
    const win32_window_message &message = reading.message;
    const gltfx_vec2_screen pixel = reading.pixel;
    const gltfx_time_point now = reading.now;
    // No modifier bits on mouse facts: the held modifiers belong to the keyboard path. The
    // system's own button code goes only with the button facts, from the same message.
    input_fact fact;
    fact.kind = kind;
    fact.button = button;
    if (kind == input_fact_kind::mouse_button_pressed ||
        kind == input_fact_kind::mouse_button_released) {
        fact.native_code = native_button_code_of(message);
    }
    fact.pixel_position = pixel;
    fact.logical_position = logical_position_of(pixel, message.dpi);
    fact.received_at = now;
    if (kind == input_fact_kind::wheel_scrolled) {
        fact.wheel_notches = wheel_notches_of(message);
    }
    m_step.apply(fact);
}

void window_mouse::deliver_move_if_new(const win32_window_message &message, gltfx_vec2_screen pixel,
                                       gltfx_time_point now) noexcept {
    if (m_presence.moved_to(pixel)) {
        deliver(input_fact_kind::mouse_moved, gltfx_mouse_button::none, {message, pixel, now});
    }
}

void window_mouse::enter_if_outside(const win32_window_message &message, gltfx_vec2_screen pixel,
                                    gltfx_time_point now) noexcept {
    if (m_presence.enter()) {
        arm_leave_notice(message.hwnd);
        deliver(input_fact_kind::mouse_entered, gltfx_mouse_button::none, {message, pixel, now});
        // The entry records the position it came from: a move to the same place, right after the
        // entry, is no move (as in Wayland, where entering sends no motion). The answer is dropped.
        static_cast<void>(m_presence.moved_to(pixel));
    }
}

bool window_mouse::handle_button(const win32_window_message &message, LRESULT &out,
                                 gltfx_time_point now) noexcept {
    const auto button = mouse_button_of(message);
    m_last_point = point_of_lparam(message.lparam);
    const auto pixel = pixel_position_of(m_last_point);
    enter_if_outside(message, pixel, now);
    deliver_move_if_new(message, pixel, now);
    deliver(input_fact_kind::mouse_button_pressed, button, {message, pixel, now});
    if (m_capture.button_pressed(button) == capture_request::take) {
        static_cast<void>(SetCapture(message.hwnd));
    }
    out = is_side_button(button) ? TRUE : 0;
    return true;
}

bool window_mouse::handle_button_up(const win32_window_message &message, LRESULT &out,
                                    gltfx_time_point now) noexcept {
    const auto button = mouse_button_of(message);
    m_last_point = point_of_lparam(message.lparam);
    const auto pixel = pixel_position_of(m_last_point);
    deliver_move_if_new(message, pixel, now);
    // The fact goes out first; the capture is given back after it, as the capture rule says.
    deliver(input_fact_kind::mouse_button_released, button, {message, pixel, now});
    if (m_capture.button_released(button) == capture_request::give_back) {
        static_cast<void>(ReleaseCapture());
    }
    if (!m_capture.any_button_down()) {
        const bool inside = inside_client(message.hwnd, m_last_point);
        if (m_presence.last_button_released(inside)) {
            deliver(input_fact_kind::mouse_left, gltfx_mouse_button::none, {message, pixel, now});
        } else if (inside) {
            // The last release inside: the leave notice may have been spent during the drag.
            arm_leave_notice(message.hwnd);
        }
    }
    out = is_side_button(button) ? TRUE : 0;
    return true;
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
