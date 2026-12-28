// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_boundary_state.hpp"

#include "draw2d/sweep_wave_order.hpp"

namespace glintfx::draw2d {

namespace {

// Queues the start and the finish of every piece: 2m events, one pair per piece id.
boundary_status seed_events(boundary_state &state) noexcept {
    for (std::size_t i = 0; i < state.piece_count; ++i) {
        const auto id = static_cast<std::uint32_t>(i);
        if (!push_event(state.allocator, state.queue,
                        sweep_event{sweep_event_kind::start, id, 0}) ||
            !push_event(state.allocator, state.queue,
                        sweep_event{sweep_event_kind::finish, id, 0})) {
            return boundary_status::out_of_memory;
        }
    }
    return boundary_status::ok;
}

template <typename Element> void release_block(const batch_allocator &allocator, Element &buffer) {
    if (buffer.data != nullptr) {
        allocator.release(buffer.data);
    }
    buffer = {};
}

} // namespace

boundary_status init_boundary_state(boundary_state &state,
                                    std::span<const polygon_piece> swept_pieces) noexcept {
    state.view = sweep_side_view{swept_pieces.data(), &state.predicate_calls};
    state.cmp.view = state.view;
    state.piece_count = swept_pieces.size();
    state.queue.less = sweep_event_before;
    state.queue.context = &state.view;
    if (!status_init(state.allocator, state.tree)) {
        return boundary_status::out_of_memory;
    }
    if (!ensure_room(state.allocator, state.below, state.piece_count)) {
        return boundary_status::out_of_memory;
    }
    state.below.size = state.piece_count; // every slot is written when its piece starts
    return seed_events(state);
}

void release_boundary_state(boundary_state &state) noexcept {
    release_event_queue(state.allocator, state.queue);
    status_release(state.allocator, state.tree);
    release_block(state.allocator, state.starts);
    release_block(state.allocator, state.below);
}

void charge_find_below(boundary_state &state) noexcept {
    std::uint64_t height = 0;
    while ((std::uint64_t{1} << height) < state.active + 1) {
        ++height;
    }
    state.find_below_charge += 2 * height + 1;
}

std::uint64_t boundary_cost(const boundary_state &state) noexcept {
    return state.queue.comparisons + state.tree.visits + state.find_below_charge +
           state.predicate_calls + state.sort_steps;
}

} // namespace glintfx::draw2d
