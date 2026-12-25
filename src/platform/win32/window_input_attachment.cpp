// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/window_input_attachment.hpp"

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "platform/win32/mouse_button_count.hpp"
#include "platform/win32/system_keyboard_sources.hpp"

namespace glintfx::platform {

selected_window_input make_window_input(const selected_window_adapter &) noexcept {
    return window_input(system_keyboard_sources());
}

bool attach_window_input(glintfx::display_impl &, selected_window_adapter &adapter,
                         selected_window_input &input, std::uint32_t) noexcept {
    adapter.set_input_route(input.route());
    return true;
}

void detach_window_input(glintfx::display_impl &, selected_window_adapter &adapter) noexcept {
    adapter.set_input_route(win32_input_route{});
}

gltfx_rslt<std::uint32_t> system_mouse_button_count() noexcept {
    return gltfx_rslt<std::uint32_t>::ok(mouse_button_count(&::GetSystemMetrics));
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
