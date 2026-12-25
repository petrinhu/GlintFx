// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/err.hpp>

#include "platform/input/input_step_roster.hpp"

namespace glintfx {

// The two ends of the link between a window and the system's input: attach and detach. Plain
// function pointers with a context, so a test can stand in for the system. In the library the
// context is the display, and the ends are the functions of platform/win32 or platform/wayland.
struct window_input_ends {
    void *context = nullptr;
    bool (*attach)(void *context) noexcept = nullptr;
    void (*detach)(void *context) noexcept = nullptr;
};

// Holds the link of one window for as long as the window lives. It is the LAST member of
// window_impl, so it is destroyed first: the input leaves the system before the surface dies.
// Only gltfx_window::open calls link(), once.
class window_input_link {
  public:
    window_input_link() noexcept = default;
    window_input_link(const window_input_link &) = delete;
    window_input_link &operator=(const window_input_link &) = delete;
    ~window_input_link();

    // Attaches the window. When the system refuses for lack of memory, nothing stays attached and
    // the answer is out_of_memory; the destructor then has nothing to detach.
    [[nodiscard]] gltfx_rslt<void> link(window_input_ends ends) noexcept;

  private:
    window_input_ends m_ends{};
    bool m_linked = false;
};

// The attach end the window facade gives the link. Joins the roster first, because the system's
// attach reads the id the join gives, then calls `attach`. When the system refuses for lack of
// memory, the member leaves the roster again before the refusal is answered: the roster never
// keeps a window whose input is not attached, so no later pump steps a window that is gone.
[[nodiscard]] bool join_roster_then_attach(input_step_roster &roster, input_step_member &member,
                                           bool (*attach)(void *context) noexcept,
                                           void *context) noexcept;

} // namespace glintfx
