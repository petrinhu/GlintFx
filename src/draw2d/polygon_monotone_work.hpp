// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_corners.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_monotone.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/sweep_side.hpp"
#include "draw2d/sweep_status_tree.hpp"

// draw2d/polygon_monotone_work.hpp - R2D-FILL-POLYGON, P5c-2 (Emenda 16). The state that the sweep
// of the partition and the trace of its regions share. Internal to the partition (GL-17: the work
// is split in two files, one state).
namespace glintfx::draw2d {

inline constexpr std::uint32_t k_no_corner = 0xFFFFFFFFu;

// The six rows of Emenda 16, section 1.
enum class corner_kind : std::uint8_t { start, split, end, merge, regular_above, regular_below };

struct monotone_work {
    // reason: reference member, bound by aggregate init at every construction site.
    // cppcheck-suppress uninitMemberVarNoCtor
    const batch_allocator &allocator;
    std::span<const filled_edge> filled;
    std::span<const filled_corner> corners;
    monotone_report &report;
    pod_buffer<polygon_piece> view{};
    sweep_status_tree tree{};
    sweep_cmp_context cmp{};
    pod_buffer<std::uint32_t> helper{};     // by filled edge: its helper corner, or k_no_corner
    pod_buffer<corner_kind> kind{};         // by corner
    pod_buffer<std::uint32_t> in_corner{};  // by filled edge: the corner whose edge_in it is
    pod_buffer<std::uint32_t> out_corner{}; // by filled edge: the corner whose edge_out it is
    pod_buffer<std::uint32_t> diag_ends{};  // diagonals, as pairs of corners
    std::size_t diagonal_count = 0;
    std::uint64_t active = 0;
    std::uint64_t find_below_charge = 0;
    // the trace: directed edges (painted on the left), grouped by point
    pod_buffer<std::uint32_t> group_of{};
    pod_buffer<std::uint32_t> group_start{};
    pod_buffer<std::uint32_t> cursor{};
    pod_buffer<std::uint32_t> out_list{};
    pod_buffer<std::uint32_t> dir_from{};
    pod_buffer<std::uint32_t> dir_to{};
    pod_buffer<std::uint8_t> visited{};
    pod_buffer<std::uint32_t> ring{};
};

// The boundary edge read by the sweep: the start of its painted-left walk, and its end.
inline glintfx::gltfx_vec2_world walk_start(const filled_edge &e) noexcept {
    return e.filled_on_left ? e.left : e.right;
}
inline glintfx::gltfx_vec2_world walk_end(const filled_edge &e) noexcept {
    return e.filled_on_left ? e.right : e.left;
}
// Tree membership (Emenda 16, section 0): the region is painted above the edge, that is, its
// painted-left walk goes up in point_before. Vertical edges follow the same rule.
inline bool in_tree_order(const filled_edge &e) noexcept {
    return point_before(walk_start(e), walk_end(e));
}

// Sets `table` to n elements, all to be written by the caller. False when the allocator refused.
template <typename T>
[[nodiscard]] bool reserve_table(const batch_allocator &allocator, pod_buffer<T> &table,
                                 std::size_t n) noexcept {
    if (!ensure_room(allocator, table, n)) {
        return false;
    }
    table.size = n;
    return true;
}

template <typename T>
void release_table(const batch_allocator &allocator, pod_buffer<T> &table) noexcept {
    if (table.data != nullptr) {
        allocator.release(table.data);
    }
    table = {};
}

// The sweep (polygon_monotone.cpp): classifies the corners, sweeps them and adds the diagonals.
[[nodiscard]] boundary_status prepare_sweep(monotone_work &w) noexcept;
[[nodiscard]] boundary_status sweep_corners(monotone_work &w) noexcept;

// The trace (polygon_monotone_regions.cpp): the regions of the diagonal subdivision.
[[nodiscard]] boundary_status trace_regions(monotone_work &w, monotone_set &set) noexcept;

void release_work(monotone_work &w) noexcept;

} // namespace glintfx::draw2d
