// SPDX-License-Identifier: AGPL-3.0-or-later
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

void track_leave(HWND window) noexcept {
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
    switch (message.msg) {
    case WM_MOUSEMOVE: {
        m_last_point = point_of_lparam(message.lparam);
        const auto pixel = pixel_position_of(m_last_point);
        enter_if_outside(message, pixel, now);
        if (m_presence.moved_to(pixel)) {
            deliver(input_fact_kind::mouse_moved, gltfx_mouse_button::none, message, pixel, now);
        }
        out = 0;
        return true;
    }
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
    case WM_MOUSEHWHEEL: {
        // The wheel reports screen coordinates; the input step wants client pixels. A wheel from
        // outside the window does not enter it.
        POINT point = point_of_lparam(message.lparam);
        if (ScreenToClient(message.hwnd, &point) == 0) {
            return false;
        }
        m_last_point = point;
        deliver(input_fact_kind::wheel_scrolled, gltfx_mouse_button::none, message,
                pixel_position_of(point), now);
        out = 0;
        return true;
    }
    case WM_MOUSELEAVE:
        if (m_presence.leave(m_capture.any_button_down())) {
            deliver(input_fact_kind::mouse_left, gltfx_mouse_button::none, message,
                    pixel_position_of(m_last_point), now);
        }
        out = 0;
        return true;
    case WM_CAPTURECHANGED:
        // Our own release gives the capture back with no button down: nothing is canceled. A
        // capture taken by another window while a button is still down cancels the buttons, and
        // if the pointer is outside, the leave is delivered as the last button comes up.
        if (m_capture.any_button_down()) {
            static_cast<void>(m_capture.cancel_all());
            deliver(input_fact_kind::mouse_capture_lost, gltfx_mouse_button::none, message,
                    pixel_position_of(m_last_point), now);
            if (m_presence.last_button_released(inside_client(message.hwnd, m_last_point))) {
                deliver(input_fact_kind::mouse_left, gltfx_mouse_button::none, message,
                        pixel_position_of(m_last_point), now);
            }
        }
        return false;
    default:
        return false;
    }
}

void window_mouse::focus_lost(HWND window) noexcept {
    static_cast<void>(window);
    // The capture is gone with the focus: the buttons are no longer ours to track. The input
    // step cancels the held buttons itself, on the focus fact the window input delivers.
    static_cast<void>(m_capture.cancel_all());
}

void window_mouse::deliver(input_fact_kind kind, gltfx_mouse_button button,
                           const win32_window_message &message, gltfx_vec2_screen pixel,
                           gltfx_time_point now) noexcept {
    // No modifier bits on mouse facts: the held modifiers belong to the keyboard path. The
    // system's own button code goes with the fact, from the same message.
    input_fact fact;
    fact.kind = kind;
    fact.button = button;
    fact.native_code = native_button_code_of(message);
    fact.pixel_position = pixel;
    fact.logical_position = logical_position_of(pixel, message.dpi);
    fact.received_at = now;
    if (kind == input_fact_kind::wheel_scrolled) {
        fact.wheel_notches = wheel_notches_of(message);
    }
    m_step.apply(fact);
}

void window_mouse::enter_if_outside(const win32_window_message &message, gltfx_vec2_screen pixel,
                                    gltfx_time_point now) noexcept {
    // mouse_entered carries the position of the entry: moved_to drops a move to the same
    // position, so the entry cannot rely on it.
    if (m_presence.enter()) {
        track_leave(message.hwnd);
        deliver(input_fact_kind::mouse_entered, gltfx_mouse_button::none, message, pixel, now);
    }
}

bool window_mouse::handle_button(const win32_window_message &message, LRESULT &out,
                                 gltfx_time_point now) noexcept {
    const auto button = mouse_button_of(message);
    m_last_point = point_of_lparam(message.lparam);
    const auto pixel = pixel_position_of(m_last_point);
    enter_if_outside(message, pixel, now);
    deliver(input_fact_kind::mouse_button_pressed, button, message, pixel, now);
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
    // The fact goes out first; the capture is given back after it, as the capture rule says.
    deliver(input_fact_kind::mouse_button_released, button, message, pixel, now);
    if (m_capture.button_released(button) == capture_request::give_back) {
        static_cast<void>(ReleaseCapture());
    }
    if (!m_capture.any_button_down() &&
        m_presence.last_button_released(inside_client(message.hwnd, m_last_point))) {
        deliver(input_fact_kind::mouse_left, gltfx_mouse_button::none, message, pixel, now);
    }
    out = is_side_button(button) ? TRUE : 0;
    return true;
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
