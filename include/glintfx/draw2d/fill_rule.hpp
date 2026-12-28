// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// draw2d/fill_rule.hpp. Which points of a polygon
// count as inside. Values are only appended, at the end: no value is ever renumbered or reused
// (APPEND-ONLY, as in frame_2d_report.hpp), so a new rule takes the next number.

namespace glintfx {

enum class gltfx_fill_rule : std::uint8_t {
    // A point is inside when the outlines wind around it a total number of times that is not zero,
    // counting direction: one turn one way counts +1, one turn the other way counts -1. A hole
    // therefore runs in the opposite direction to the outline around it. This is the zero value of
    // the enum: gltfx_fill_rule{} names it (D-WP1-0224: the rule has no default argument).
    nonzero = 0,
    // A point is inside when a ray from it crosses the outlines an odd number of times, whatever
    // their direction. A shape drawn twice over itself is empty, and the direction of an outline
    // does not matter.
    even_odd = 1,
};

} // namespace glintfx
