// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/sweep_wave_result.hpp"

// draw2d/sweep_wave_pairs.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, §3). The pairs that a
// wave registers while it sweeps, and the classification that turns each distinct pair into its
// unit and its cut points, once, after the sweep. A pair is two segment ids, stored with a < b.
// Pure: no operating system.
namespace glintfx::draw2d {

struct wave_pair {
    std::uint32_t a = 0;
    std::uint32_t b = 0;
};

// Adds the pair of x and y, stored in id order. False when the allocator refused.
[[nodiscard]] bool add_pair(const batch_allocator &allocator, pod_buffer<wave_pair> &pairs,
                            std::uint32_t x, std::uint32_t y) noexcept;

// Sorts the pairs and drops the repeats, so each pair is classified once.
void sort_unique_pairs(pod_buffer<wave_pair> &pairs) noexcept;

// True when the two stored segments cross properly: one unit, both edges split at one shared point.
[[nodiscard]] bool crosses_properly(const polygon_piece &a, const polygon_piece &b) noexcept;

// Classifies one pair of the wave's pieces: adds its unit to `out.counted`, appends its cut points
// to `out.cuts` (targets are piece ids), and sets `out.moved` for a proper crossing whose rounded
// point is not exact. False when the allocator refused.
[[nodiscard]] bool cut_pair(const batch_allocator &allocator,
                            const pod_buffer<polygon_piece> &swept_pieces, wave_pair pair,
                            wave_result &out) noexcept;

} // namespace glintfx::draw2d
