// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/nine_patch_check.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "draw2d/nine_patch_geometry.hpp"
#include "draw2d/nine_patch_tiles.hpp"
#include "draw2d/texture_region_check.hpp"

// draw2d/nine_patch_check.cpp - N4 of R2D-NINEPATCH: the checks of nine_patch_check.hpp, in their
// order. The values of the call are read as one list of twenty, so that NaN is asked of all of them
// before an infinity is asked of any (position 1 holds over every value). Pure: no allocation, no
// throw.

namespace glintfx::draw2d {
namespace {

using refusal = glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_nine_patch_repeat;
using glintfx::gltfx_texture_mirror;

constexpr std::size_t kValues = 20;

// The twenty values: rectangle corner (0, 1) and size (2, 3), region corner (4, 5) and size
// (6, 7), tint (8 to 11), the four cuts (12 to 15) and the four widths (16 to 19).
std::array<double, kValues> values_of(const nine_patch_call &call) noexcept {
    const glintfx::gltfx_nine_patch_paint &paint = call.paint;
    const glintfx::gltfx_rect_texel &source = paint.region.source;
    return {call.rect.corner.x,
            call.rect.corner.y,
            call.rect.size.x,
            call.rect.size.y,
            source.corner.x,
            source.corner.y,
            source.size.x,
            source.size.y,
            static_cast<double>(paint.tint.red),
            static_cast<double>(paint.tint.green),
            static_cast<double>(paint.tint.blue),
            static_cast<double>(paint.tint.alpha),
            paint.patch.slices.top,
            paint.patch.slices.right,
            paint.patch.slices.bottom,
            paint.patch.slices.left,
            paint.patch.border_widths.top,
            paint.patch.border_widths.right,
            paint.patch.border_widths.bottom,
            paint.patch.border_widths.left};
}

// A size is a width or a height: the rectangle's (2, 3), the region's (6, 7), and every cut and
// width (12 to 19). The corners (0, 1, 4, 5) and the tint (8 to 11) are not sizes.
constexpr bool is_size(std::size_t slot) noexcept {
    return slot == 2 || slot == 3 || slot == 6 || slot == 7 || slot >= 12;
}

bool any_nan(const std::array<double, kValues> &values) noexcept {
    for (const double value : values) {
        if (std::isnan(value)) {
            return true;
        }
    }
    return false;
}

bool any_infinite(const std::array<double, kValues> &values) noexcept {
    for (const double value : values) {
        if (std::isinf(value)) {
            return true;
        }
    }
    return false;
}

bool any_negative_size(const std::array<double, kValues> &values) noexcept {
    for (std::size_t slot = 0; slot < kValues; ++slot) {
        if (is_size(slot) && values[slot] < 0.0) {
            return true;
        }
    }
    return false;
}

// A switch over every value, with `return false;` after it: a value a newer glintfx adds is
// refused, and never taken for a default (docs/api-conventions.md R4).
bool is_known_mirror(gltfx_texture_mirror mirror) noexcept {
    switch (mirror) {
    case gltfx_texture_mirror::none:
    case gltfx_texture_mirror::flip_left_right:
    case gltfx_texture_mirror::flip_top_bottom:
    case gltfx_texture_mirror::flip_left_right_and_top_bottom:
        return true;
    }
    return false;
}

bool is_known_repeat(gltfx_nine_patch_repeat repeat) noexcept {
    switch (repeat) {
    case gltfx_nine_patch_repeat::stretch:
    case gltfx_nine_patch_repeat::repeat:
    case gltfx_nine_patch_repeat::rounded:
    case gltfx_nine_patch_repeat::space:
        return true;
    }
    return false;
}

bool known_options(const nine_patch_call &call) noexcept {
    const glintfx::gltfx_nine_patch &patch = call.paint.patch;
    return is_known_mirror(call.paint.region.mirror) && is_known_repeat(patch.repeat_horizontal) &&
           is_known_repeat(patch.repeat_vertical);
}

// The frame's tiles against the cap. The count is saturated at one more than the cap, so the
// comparison sees every excess; the count never walks the tiles.
bool too_many_tiles(const nine_patch_call &call) noexcept {
    const std::array<nine_patch_piece, 9> parts =
        split_nine_patch(call.paint.region.source, call.paint.patch, call.rect);
    return nine_patch_frame_tile_count(parts, call.paint.patch) > nine_patch_tile_cap;
}

} // namespace

refusal refusal_of_nine_patch_call(const nine_patch_call &call) noexcept {
    const std::array<double, kValues> values = values_of(call);
    if (any_nan(values)) {
        return refusal::not_a_number;
    }
    if (any_infinite(values)) {
        return refusal::infinite;
    }
    if (any_negative_size(values)) {
        return refusal::negative_size;
    }
    if (!known_options(call)) {
        return refusal::unknown_option;
    }
    if (call.owner != refusal::none) {
        return call.owner;
    }
    const refusal region = refusal_of_region_range(call.paint.region.source, call.extent);
    if (region != refusal::none) {
        return region;
    }
    return too_many_tiles(call) ? refusal::too_many_vertices : refusal::none;
}

} // namespace glintfx::draw2d
