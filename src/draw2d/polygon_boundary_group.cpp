// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_boundary_group.hpp"

#include <algorithm>
#include <cstdint>

#include "draw2d/sweep_wave_band.hpp"
#include "draw2d/sweep_wave_order.hpp"

namespace glintfx::draw2d {

namespace {

boundary_status from_op(status_op op) noexcept {
    if (op == status_op::ok) {
        return boundary_status::ok;
    }
    return op == status_op::refused ? boundary_status::out_of_memory : boundary_status::fault;
}

// Takes a finish out of the tree, at the point being processed.
boundary_status erase_finish(boundary_state &state, std::uint32_t id,
                             const sweep_point &point) noexcept {
    state.cmp.point = point;
    const status_order order{cmp_delete, &state.cmp};
    const boundary_status st = from_op(status_erase(state.tree, id, order));
    if (st == boundary_status::ok) {
        --state.active;
    }
    return st;
}

// Handles one event of the point: a finish leaves the tree now, a start waits in `starts`.
boundary_status handle_event(boundary_state &state, const sweep_event &event,
                             const sweep_point &point) noexcept {
    if (event.kind == sweep_event_kind::finish) {
        return erase_finish(state, event.a, point);
    }
    if (!ensure_room(state.allocator, state.starts, 1)) {
        return boundary_status::out_of_memory;
    }
    state.starts.data[state.starts.size++] = event.a;
    return boundary_status::ok;
}

bool at_point(const boundary_state &state, const sweep_point &point) noexcept {
    return state.queue.heap.size > 0 &&
           compare_sweep_points(state.view, event_point(state.view, state.queue.heap.data[0]),
                                point) == 0;
}

// Pops the least event and every event at its point (E3: finishes first, then starts).
boundary_status take_point(boundary_state &state, sweep_point &point) noexcept {
    sweep_event event{};
    if (!pop_event(state.queue, event)) {
        return boundary_status::fault;
    }
    point = event_point(state.view, event);
    state.starts.size = 0;
    boundary_status st = handle_event(state, event, point);
    while (st == boundary_status::ok && at_point(state, point)) {
        if (!pop_event(state.queue, event)) {
            return boundary_status::fault;
        }
        st = handle_event(state, event, point);
    }
    return st;
}

// The winding just above the nearest piece strictly below the point, or 0 when there is none.
std::int64_t winding_below_point(boundary_state &state, const sweep_point &point) noexcept {
    charge_find_below(state);
    const band_query query{state.allocator, state.tree, state.view, point};
    std::uint32_t nearest = 0;
    if (!find_below(query, nearest)) {
        return 0;
    }
    return state.below.data[nearest] + state.view.segs[nearest].weight;
}

// Sorts the starts in dir_less_right order, counting every comparison.
void sort_starts(boundary_state &state) noexcept {
    const sweep_side_view view = state.view;
    std::uint64_t *steps = &state.sort_steps;
    std::sort(state.starts.data, state.starts.data + state.starts.size,
              [view, steps](std::uint32_t x, std::uint32_t y) noexcept {
                  ++*steps;
                  return dir_less_right(view, x, y);
              });
}

// Gives each starting piece the winding below it, then places it in the tree.
boundary_status place_starts(boundary_state &state, const sweep_point &point,
                             std::int64_t running) noexcept {
    sort_starts(state);
    const status_order order{cmp_insert, &state.cmp};
    state.cmp.point = point;
    for (std::size_t i = 0; i < state.starts.size; ++i) {
        const std::uint32_t id = state.starts.data[i];
        state.below.data[id] = running;
        running += state.view.segs[id].weight;
        const boundary_status st = from_op(status_insert(state.allocator, state.tree, id, order));
        if (st != boundary_status::ok) {
            return st;
        }
        ++state.active;
    }
    state.starts.size = 0;
    return boundary_status::ok;
}

} // namespace

boundary_status process_next_point(boundary_state &state) noexcept {
    sweep_point point{};
    const boundary_status taken = take_point(state, point);
    if (taken != boundary_status::ok) {
        return taken;
    }
    // Finishes are already out of the tree, so the nearest piece below is one that goes on past.
    return place_starts(state, point, winding_below_point(state, point));
}

} // namespace glintfx::draw2d
