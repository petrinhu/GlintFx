// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "platform/input/input_target_table.hpp"
#include "platform/wayland/input_fact_sink.hpp"

// platform/wayland/keyboard_event_router.hpp - WL-KEYBOARD atom 4, the part that does not touch
// the protocol (ordem-wl-entrada.md section 2.1, rule 4). It turns the events read from
// wl_keyboard into input facts for the window that has the focus. Modifiers come from the list
// of enter, never from the modifiers event (which arrives before and after it). A surface with
// no window of ours gives no focus, and the keys that follow are ignored. Keys are the kernel's
// codes, unchanged. Repeat rate and delay go to the sink as they arrive.

namespace glintfx::platform {

class keyboard_event_router {
  public:
    keyboard_event_router(const input_target_table &targets, const input_fact_sink &sink) noexcept;

    void enter(std::uintptr_t surface, std::span<const std::uint32_t> keys) noexcept;
    // The focus lost is the window that had it, whatever surface the event names (rule 4).
    void leave() noexcept;
    void key(std::uint32_t evdev_code, bool pressed) noexcept;
    void repeat_info(std::int32_t rate_per_s, std::int32_t delay_ms) noexcept;
    // The window is being removed: it loses the focus without a focus_lost (rule 5).
    void forget_window(std::uint32_t window) noexcept;
    // Delivers focus_lost to the window that has the focus, if any, before the keyboard goes.
    void close() noexcept;

    [[nodiscard]] bool has_focus() const noexcept { return m_window.has_value(); }

  private:
    void deliver(const glintfx::input_fact &fact) noexcept;

    const input_target_table &m_targets;
    input_fact_sink m_sink;
    std::optional<std::uint32_t> m_window;
    std::uint8_t m_modifier_bits = 0;
};

} // namespace glintfx::platform
