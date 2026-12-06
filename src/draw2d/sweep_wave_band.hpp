// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/sweep_side.hpp"
#include "draw2d/sweep_status_tree.hpp"

// draw2d/sweep_wave_band.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E5 and pseudocode of
// §3). The queries of the status tree that a sweep point needs: the band of active segments that
// pass through the point (coleta_faixa), and the nearest active segment below and above it
// (predecessor and successor). Each query descends from the root and reads the tree; none writes to
// it. Pure: no operating system.
namespace glintfx::draw2d {

// Everything one query reads: the allocator for the output, the tree, the segments, and the point.
struct band_query {
    // reason: reference member, bound by aggregate init at every construction site; a default
    // initializer (default_batch_allocator()) would let a site that forgets the caller's allocator
    // compile and silently bypass it, including the failing allocator of the out-of-memory tests
    // (R3).
    // cppcheck-suppress uninitMemberVarNoCtor
    const batch_allocator &allocator;
    const sweep_status_tree &tree;
    sweep_side_view view;
    sweep_point point;
};

// Appends to `out`, in tree order, every active segment whose side against the point is 0. False
// when the allocator refused; `out` is then partial and the caller refuses the call.
[[nodiscard]] bool collect_band(const band_query &query, pod_buffer<std::uint32_t> &out) noexcept;

// The greatest active segment with side > 0 (strictly below the point). False when there is none.
[[nodiscard]] bool find_below(const band_query &query, std::uint32_t &out) noexcept;

// The least active segment with side < 0 (strictly above the point). False when there is none.
[[nodiscard]] bool find_above(const band_query &query, std::uint32_t &out) noexcept;

} // namespace glintfx::draw2d
