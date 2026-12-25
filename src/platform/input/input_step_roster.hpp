// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "glintfx/core/time.hpp"

// The window system's list of input steps, and who closes when.
//
// A window with an open loop keeps running its loop, so it is not closed by a pump or by
// another window's step. The list is intrusive: the links live inside the members, so join()
// and leave() never allocate and never fail.
//
// Closing rule:
//   - close_after_step_of(own): closes `own` itself, then every OTHER member whose open_loops
//     is 0.
//   - close_after_pump(): closes only the members whose open_loops is 0.
//   - Each member is closed at most once per call.
namespace glintfx {

struct input_step_member {
    void *context = nullptr;
    void (*close)(void *context, gltfx_time_point now) noexcept = nullptr;
    std::uint32_t id = 0; // set by join(); ids are given in order, starting at 1
    std::uint32_t open_loops = 0;
    input_step_member *next = nullptr;
    input_step_member *previous = nullptr;
};

class input_step_roster {
  public:
    // Adds the member at the front of the list and gives it the next id.
    void join(input_step_member &member) noexcept;
    // Removes the member from anywhere in the list. A member that left is not closed by the
    // rule above, and find() no longer returns it.
    void leave(input_step_member &member) noexcept;
    void close_after_step_of(input_step_member &own, gltfx_time_point now) noexcept;
    void close_after_pump(gltfx_time_point now) noexcept;
    // Calls visit once for every member in the list, in list order, with no allocation. The
    // next link is read before the call, so visit may leave its own member.
    void for_each(void (*visit)(void *context, input_step_member &member) noexcept,
                  void *context) noexcept;

    // The member with this id, or nullptr if the id is unknown or its window left.
    [[nodiscard]] input_step_member *find(std::uint32_t id) noexcept;

  private:
    void close_each_without_loop(input_step_member *skip, gltfx_time_point now) noexcept;

    input_step_member *m_head = nullptr;
    std::uint32_t m_next_id = 1;
};

} // namespace glintfx
