// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/vec2.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_piece.hpp"

// draw2d/polygon_rebuild.hpp - R2D-FILL-POLYGON, P4. Applies one round's events: every piece is cut
// at the points its events name, and the pieces that result are canonical again (left to right,
// weight kept, zero-length dropped). Pure: no operating system.
namespace glintfx::draw2d {

// A point to put into the piece with index `target` of the round's list.
struct split_event {
    std::uint32_t target = 0;
    glintfx::gltfx_vec2_world point{};
};

// Sorts `events` in place, by target and then by point. Writes the cut pieces to `out` (empty on
// entry). False when the allocator refused; `out` is then partial and the caller refuses the call.
[[nodiscard]] bool rebuild_pieces(const batch_allocator &allocator,
                                  const pod_buffer<polygon_piece> &swept_pieces,
                                  pod_buffer<split_event> &events,
                                  pod_buffer<polygon_piece> &out) noexcept;

} // namespace glintfx::draw2d
