// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/sweep_wave_result.hpp"

// draw2d/sweep_wave.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, §1 and §3). One static sweep
// wave: a Bentley-Ottmann sweep over a FIXED set of segments, with exact predicates. Nothing is
// rounded and nothing is cut inside a wave: the cuts it finds are returned, and the caller applies
// them between one wave and the next. Pure: no operating system.
namespace glintfx::draw2d {

// The internal ceiling of registered pairs in one wave (a constant of the code, not published).
inline constexpr std::size_t k_wave_pair_ceiling = std::size_t{1} << 17;

// Runs one wave over `pieces`, which must be sorted by piece_before. `result` must be empty on
// entry; on any status the caller releases it with release_wave_result.
[[nodiscard]] wave_status run_sweep_wave(const batch_allocator &allocator,
                                         const pod_buffer<polygon_piece> &swept_pieces,
                                         wave_result &result) noexcept;

void release_wave_result(const batch_allocator &allocator, wave_result &result) noexcept;

} // namespace glintfx::draw2d
