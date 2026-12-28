// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/window_input.hpp"

#if defined(_WIN32)

#include "platform/win32/window_message.hpp"

namespace glintfx::platform {

window_input::window_input(keyboard_sources sources) noexcept
    : m_step(), m_keyboard(m_step, sources), m_mouse(m_step) {}

win32_input_route window_input::route() noexcept {
    return win32_input_route{this, &window_input::route_handle};
}

bool window_input::route_handle(void *context, const win32_window_message &message,
                                LRESULT &out_result) noexcept {
    auto *self = static_cast<window_input *>(context);
    // One clock read for the whole message: the keyboard and the mouse see the same time.
    const gltfx_time_point now = gltfx_now();
    // The focus messages are delivered once per focus: a repeat WM_SETFOCUS is not a second gain.
    if (message.msg == WM_SETFOCUS) {
        if (!self->m_has_focus) {
            self->m_has_focus = true;
            (void)self->m_keyboard.handle(message, now);
        }
        out_result = 0;
        return true;
    }
    if (message.msg == WM_KILLFOCUS) {
        // A focus loss with no focus gained before it is no fact (the window never had it).
        if (!self->m_has_focus) {
            out_result = 0;
            return true;
        }
        self->m_has_focus = false;
    }
    // Keyboard and focus first. The keyboard answer is set here and never reset afterwards.
    const bool consumed = self->m_keyboard.handle(message, now);
    if (message.msg == WM_KILLFOCUS) {
        // After the focus-lost fact: the held buttons are canceled, then the capture is given back.
        self->m_mouse.focus_lost(message.hwnd, now);
    }
    if (consumed) {
        out_result = 0;
        return true;
    }
    // What the keyboard did not take goes to the window mouse; its answer is the route's answer.
    if (is_pointer_message(message.msg)) {
        LRESULT answer = 0;
        const bool taken = self->m_mouse.handle(message, answer, now);
        if (taken) {
            out_result = answer;
        }
        return taken;
    }
    return false;
}

void window_input::attach(HWND hwnd, gltfx_time_point now) noexcept {
    if (!m_has_focus && hwnd != nullptr && ::GetFocus() == hwnd) {
        m_has_focus = true;
        (void)m_keyboard.handle(win32_window_message{hwnd, WM_SETFOCUS, 0, 0, 96}, now);
    }
}

void window_input::close_step(gltfx_time_point now) noexcept {
    m_keyboard.before_step_close(now);
    m_step.close(now);
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
