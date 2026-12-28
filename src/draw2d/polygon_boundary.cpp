// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_boundary.hpp"

#include "draw2d/polygon_boundary_emit.hpp"
#include "draw2d/polygon_boundary_group.hpp"
#include "draw2d/polygon_boundary_state.hpp"

namespace glintfx::draw2d {

boundary_status fill_boundary(const batch_allocator &allocator, const boundary_input &input,
                              pod_buffer<filled_edge> &filled_edges,
                              boundary_report &report) noexcept {
    filled_edges = {};
    report = {};
    boundary_state state{allocator};
    boundary_status st = init_boundary_state(state, input.swept_pieces);
    while (st == boundary_status::ok && state.queue.heap.size > 0) {
        st = process_next_point(state);
    }
    if (st == boundary_status::ok) {
        st = emit_filled_edges(allocator, state, input.rule, filled_edges);
    }
    report.queue_comparisons = state.queue.comparisons;
    report.tree_visits = state.tree.visits;
    report.find_below_charge = state.find_below_charge;
    report.predicate_calls = state.predicate_calls;
    report.sort_steps = state.sort_steps;
    report.cost = boundary_cost(state);
    release_boundary_state(state);
    if (st != boundary_status::ok) {
        release_filled_edges(allocator, filled_edges);
    }
    return st;
}

void release_filled_edges(const batch_allocator &allocator,
                          pod_buffer<filled_edge> &filled_edges) noexcept {
    if (filled_edges.data != nullptr) {
        allocator.release(filled_edges.data);
    }
    filled_edges = {};
}

} // namespace glintfx::draw2d
