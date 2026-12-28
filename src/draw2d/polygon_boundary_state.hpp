// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/sweep_event_queue.hpp"
#include "draw2d/sweep_side.hpp"
#include "draw2d/sweep_status_tree.hpp"

// draw2d/polygon_boundary_state.hpp - R2D-FILL-POLYGON, P5b (D-WP1-0207). The state of one run of
// the boundary sweep: the pieces read through a view, the event queue with two events per piece,
// the status tree of P4, the winding below each piece, and the cost counters. Built once per call
// and released once, on every path. Memory only through the batch allocator (GL-04); no exception
// crosses the call (GL-22). Pure: no operating system.
namespace glintfx::draw2d {

struct boundary_state {
    // Motive (Emenda 6): a default initializer would let a construction site forget the caller's
    // allocator and bypass it, including the failing allocator of the R3 tests.
    // reason: reference member, bound by aggregate init at every construction site.
    // cppcheck-suppress uninitMemberVarNoCtor
    const batch_allocator &allocator;
    sweep_side_view view{};
    sweep_cmp_context cmp{};
    sweep_event_queue queue{};
    sweep_status_tree tree{};
    pod_buffer<std::uint32_t> starts{}; // the pieces that start at the point being processed
    pod_buffer<std::int64_t> below{};   // the winding on the right side of each piece, by id
    std::size_t piece_count = 0;
    std::uint64_t predicate_calls = 0;
    std::uint64_t sort_steps = 0;
    std::uint64_t active = 0;            // pieces in the tree now: inserts minus erases
    std::uint64_t find_below_charge = 0; // the height bound charged for every descent
};

// Sets the state over `pieces`: the tree, the winding buffer and the 2m events. Anything the
// allocator refuses gives out_of_memory; the caller still releases the state.
[[nodiscard]] boundary_status
init_boundary_state(boundary_state &state, std::span<const polygon_piece> swept_pieces) noexcept;

// Gives every block back. Safe on a state that init_boundary_state did not finish.
void release_boundary_state(boundary_state &state) noexcept;

// Charges one descent of find_below: 2 * ceil(log2(A + 1)) + 1 for A active pieces (Andersson's
// height bound). The charge is measured, not guessed: polygon_boundary_test checks that the charged
// total covers the counted descents of its cases (find_below_charge against f.charge). It is an
// upper bound charged per call (Emenda 11).
void charge_find_below(boundary_state &state) noexcept;

// The cost of the run: the sum of the five parcels (queue, tree, descent charge, predicates,
// sorts).
[[nodiscard]] std::uint64_t boundary_cost(const boundary_state &state) noexcept;

} // namespace glintfx::draw2d
