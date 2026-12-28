// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <optional>

#include <glintfx/core/err.hpp>

#include "platform/input/input_fact.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/seat_adapter.hpp"
#include "platform/wayland/seat_input.hpp"
#include "platform/wayland/shell_adapter.hpp"

namespace glintfx::platform {

class wayland_display_adapter;

// Atom 5 (INPUT-EVENTS, ordem section 3.1): the shell, the seat and the seat's input, all over a
// connection that is already open. The connection itself stays with display_impl. Only the
// missing wl_seat is absorbed (I12): a display without a seat still opens, and every other
// refusal comes back to the caller.
// A display with no wl_seat (not_found) still opens and has no input (I12). Any other seat failure
// refuses the display. Pure: it only decides, so the rule is tested without a compositor.
[[nodiscard]] gltfx_rslt<void> absorb_missing_seat(const gltfx_rslt<void> &seat) noexcept;

class wayland_display_backend {
  public:
    wayland_display_backend() noexcept = default;
    wayland_display_backend(const wayland_display_backend &) = delete;
    wayland_display_backend &operator=(const wayland_display_backend &) = delete;
    wayland_display_backend(wayland_display_backend &&) = delete;
    wayland_display_backend &operator=(wayland_display_backend &&) = delete;
    ~wayland_display_backend();

    // Opens the shell, then the seat, then the seat's input and its cursor. `sink` is where the
    // seat sends what it reads; the window_fact_delivery of this display is the one that gives it.
    [[nodiscard]] gltfx_rslt<void> open(wayland_display_adapter &connection, input_fact_sink sink);
    // Reverse of open(): the capability route first, then the seat's input, then the seat, then
    // the shell. Safe to call twice.
    void close() noexcept;

    [[nodiscard]] wayland_shell_adapter &shell() noexcept { return m_shell; }
    // Valid from the moment open() succeeds until close(). Never null after that.
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access) reason: open() emplaces m_input first.
    [[nodiscard]] seat_input &input() noexcept { return *m_input; }

  private:
    [[nodiscard]] gltfx_rslt<void> open_seat(wayland_display_adapter &connection) noexcept;
    static void route_capabilities(void *context, const seat_capabilities &capabilities) noexcept;

    wayland_shell_adapter m_shell;
    wayland_seat_adapter m_seat;
    // Built in open(), because the sink arrives there. seat_input cannot move, so it is emplaced.
    std::optional<seat_input> m_input;
};

} // namespace glintfx::platform
