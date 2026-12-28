// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_transparency.hpp"

#include <cstddef>

namespace glintfx::image::detail {
namespace {

// The length tRNS must have for the colour type: 2 greyscale, 6 truecolour, and for an indexed
// image one byte per palette entry, no more than the palette holds. Alpha colour types never carry
// tRNS.
bool length_fits(const png_walk_state &state, std::size_t length) noexcept {
    switch (state.header.color_type) {
    case 0:
        return length == 2;
    case 2:
        return length == 6;
    case 3:
        return !state.plte_seen || length <= state.palette_entries;
    default:
        return false;
    }
}

} // namespace

png_ancillary_result png_apply_trns(const png_frame &frame, png_walk_state &state) noexcept {
    if (state.idat_seen || state.trns_seen || !length_fits(state, frame.data.size())) {
        return png_ancillary_result::malformed;
    }
    state.trns_seen = true;
    state.collected.has_transparency = true;
    state.trns_data = frame.data;
    if (!state.plte_seen) {
        state.trns_before_palette = true;
    }
    return png_ancillary_result::kept;
}

} // namespace glintfx::image::detail
