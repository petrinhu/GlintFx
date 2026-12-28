// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/window_fact_delivery.hpp"

namespace glintfx::platform {

window_fact_delivery::window_fact_delivery(input_step_roster &roster) noexcept : m_roster(roster) {}

input_fact_sink window_fact_delivery::sink() noexcept {
    return input_fact_sink{.context = this, .deliver = &deliver, .repeat_changed = &repeat_changed};
}

void window_fact_delivery::give_current_rate(wayland_window_input &input) const noexcept {
    if (m_rate_known) {
        input.configure_repeat(m_rate_per_s, m_delay);
    }
}

// Called from libwayland's C dispatch: noexcept. A fact for an id nobody holds any more is
// dropped: the window closed between the seat's event and this call.
void window_fact_delivery::deliver(void *context, std::uint32_t window,
                                   const input_fact &fact) noexcept {
    auto *self = static_cast<window_fact_delivery *>(context);
    const input_step_member *member = self->m_roster.find(window);
    if (member == nullptr || member->context == nullptr) {
        return;
    }
    static_cast<wayland_window_input *>(member->context)->apply(fact);
}

// A rate can arrive after windows are open (the seat's keyboard appears later), and the compositor
// announces it once: every open window gets it now, and each later window gets it in
// give_current_rate().
void window_fact_delivery::repeat_changed(void *context, std::uint32_t rate_per_s,
                                          gltfx_duration delay) noexcept {
    auto *self = static_cast<window_fact_delivery *>(context);
    self->m_rate_per_s = rate_per_s;
    self->m_delay = delay;
    self->m_rate_known = true;
    self->m_roster.for_each(&give_rate_to_member, self);
}

void window_fact_delivery::give_rate_to_member(void *context, input_step_member &member) noexcept {
    const auto *self = static_cast<const window_fact_delivery *>(context);
    if (member.context != nullptr) {
        static_cast<wayland_window_input *>(member.context)
            ->configure_repeat(self->m_rate_per_s, self->m_delay);
    }
}

} // namespace glintfx::platform
