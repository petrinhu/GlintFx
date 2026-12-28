// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_piece.hpp"

// draw2d/polygon_boundary.hpp - R2D-FILL-POLYGON, P5b (D-WP1-0207, D-WP1-0208, D-WP1-0209). The
// boundary of the painted set: from the pieces the sweep of P4 leaves, keep the ones whose two
// sides the fill rule decides differently, each with the side that is painted. The sweep runs in
// the order point_before, with the status tree of P4, and it never creates a point: every position
// written is a bit-for-bit copy of an end of an input piece. Pure: no operating system.
namespace glintfx::draw2d {

// One piece of the boundary of the painted set. Its ends are copies of the ends of the input piece;
// filled_on_left tells which side is painted, the side to the left of the direction left -> right.
struct filled_edge {
    glintfx::gltfx_vec2_world left;
    glintfx::gltfx_vec2_world right;
    bool filled_on_left;
};

enum class boundary_status : std::uint8_t {
    ok,
    out_of_memory,
    fault, // an internal order fault of the status tree: must never appear (G6)
};

// What the call reads: the pieces of the sweep (sorted by piece_before, as split_polygon_edges
// leaves them) and the fill rule. Grouped so the call takes at most four parameters (GL-17).
struct boundary_input {
    std::span<const polygon_piece> swept_pieces;
    // Motive: no default for the rule (D-WP1-0209): a caller that forgets it must say so at its
    // construction site, so the member has no initializer.
    // cppcheck-suppress uninitMemberVarNoCtor
    glintfx::gltfx_fill_rule rule;
};

// The cost of the call (D-WP1-0280, item 1): every node the status tree visits, every exact
// predicate, every comparison of the event queue and every comparison of the sorts.
// Every parcel is measured, except find_below_charge, which is the height bound charged per
// descent (sweep_wave_band.cpp is use-only, so the descent is not measured; the charge is an upper
// bound, D-WP1-0280 item 1 and Emenda 11). cost is the sum of the five parcels.
struct boundary_report {
    std::uint64_t cost = 0;
    std::uint64_t queue_comparisons = 0; // measured: event queue comparisons
    std::uint64_t tree_visits = 0;       // measured: nodes visited by insert and erase
    std::uint64_t find_below_charge = 0; // charged: 2 * ceil(log2(A + 1)) + 1 per descent
    std::uint64_t predicate_calls = 0;   // measured: exact predicates of the side tests
    std::uint64_t sort_steps = 0;        // measured: comparisons of the starts' sorts
};

// Writes to `filled_edges` the pieces of the boundary, in strictly increasing piece_before order.
// On ok the caller releases the block (release_filled_edges). On any other status the call has
// released every block it took and leaves `filled_edges` empty.
[[nodiscard]] boundary_status fill_boundary(const batch_allocator &allocator,
                                            const boundary_input &input,
                                            pod_buffer<filled_edge> &filled_edges,
                                            boundary_report &report) noexcept;

// Gives the block back and leaves the buffer empty.
void release_filled_edges(const batch_allocator &allocator,
                          pod_buffer<filled_edge> &filled_edges) noexcept;

} // namespace glintfx::draw2d
