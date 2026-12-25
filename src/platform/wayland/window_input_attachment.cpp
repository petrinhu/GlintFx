// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/window_input_attachment.hpp"

#include "platform/window/display_impl.hpp"

#include "platform/wayland/mouse_button_count.hpp"

namespace glintfx::platform {

selected_window_input make_window_input(const selected_window_adapter &adapter) noexcept {
    return selected_window_input(adapter.state());
}

bool attach_window_input(seat_input &seats, const window_fact_delivery &delivery,
                         const window_attachment &attachment) noexcept {
    if (!seats.add_window(attachment.adapter.surface(), attachment.id)) {
        return false;
    }
    delivery.give_current_rate(attachment.input);
    return true;
}

void detach_window_input(seat_input &seats, const selected_window_adapter &adapter) noexcept {
    seats.remove_window(adapter.surface());
}

bool attach_window_input(glintfx::display_impl &display, selected_window_adapter &adapter,
                         selected_window_input &input, std::uint32_t id) noexcept {
    return attach_window_input(display.backend.input(), display.delivery,
                               window_attachment{adapter, input, id});
}

void detach_window_input(glintfx::display_impl &display,
                         const selected_window_adapter &adapter) noexcept {
    detach_window_input(display.backend.input(), adapter);
}

gltfx_rslt<std::uint32_t> system_mouse_button_count() noexcept {
    // One answer for the whole Wayland side: the same function the Wayland mouse uses.
    return mouse_button_count();
}

} // namespace glintfx::platform
