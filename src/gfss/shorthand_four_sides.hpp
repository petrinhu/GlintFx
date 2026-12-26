// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <vector>

#include <glintfx/gfss/token.hpp>

#include "shorthand_expand_result.hpp"
#include "shorthand_longhand_table.hpp"

// shorthand_four_sides.hpp - GFSS-SHORTHAND (TODO.md wave W6, GODS_LAWS.
// md GL-17/GL-20/GL-40, docs/plano-w6-folha-de-estilo.md D-W6-3, dossie
// SS3.2): margin, padding, border-width, border-style, border-color -
// the CSS "1 to 4 values, clockwise from the top" shorthand shape. NEVER
// shared with shorthand_four_corners.cpp (border-radius's own distinct
// corner order, TL/TR/BR/BL) - two different distribution rules over
// the SAME "1 to 4 components" arity earn two files, not one with a
// mode flag (GODS_LAWS.md GL-17).
//
// THE DISTRIBUTION, FROM THE SPEC (CSS Backgrounds and Borders Level 3's
// own shorthand grammar, the SAME rule every four-sides shorthand this
// registry has shares): 1 value -> all four sides; 2 -> (top+bottom),
// (left+right); 3 -> top, (left+right), bottom; 4 -> top, right, bottom,
// left, in that order - `entry.longhands` is ALREADY in that exact
// order (shorthand_longhand_table.hpp's own header comment), so this
// family only has to pick WHICH component index feeds which longhand
// index, never reorder the table itself.

namespace glintfx::style::detail {

// Component index feeding longhand index `side` (0=top, 1=right,
// 2=bottom, 3=left), for a value written with `component_count`
// components - the spec table this file's own header comment spells in
// prose, made data. Public to the layer (ANIM-INTERPOLATE IN-3, section 8.2):
// the value-list interpolation pairs the sides by this same distribution, so
// the table lives in one place and is not copied.
[[nodiscard]] constexpr std::size_t component_index_for_side(std::size_t component_count,
                                                             std::size_t side) noexcept {
    switch (component_count) {
    case 1:
        return 0;
    case 2:
        return (side == 0 || side == 2) ? 0 : 1; // top/bottom=0, right/left=1
    case 3:
        if (side == 0) {
            return 0; // top
        }
        if (side == 2) {
            return 2; // bottom
        }
        return 1; // right/left
    default:      // 4
        return side;
    }
}

[[nodiscard]] shorthand_expand_result expand_four_sides(const std::vector<gltfx_gfss_token> &tokens,
                                                        const shorthand_longhand_entry &entry,
                                                        bool important);

} // namespace glintfx::style::detail
