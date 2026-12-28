// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_ancillary.hpp"

#include "image/png_ancillary_result.hpp"
#include "image/png_animation.hpp"
#include "image/png_background.hpp"
#include "image/png_chunk_type.hpp"
#include "image/png_colour_chunks.hpp"
#include "image/png_phys.hpp"
#include "image/png_text_chunks.hpp"
#include "image/png_transparency.hpp"

namespace glintfx::image::detail {
namespace {

using result = png_ancillary_result;

result apply_by_type(const png_frame &frame, png_walk_state &state) noexcept {
    if (png_type_equals(frame.type, "tRNS")) {
        return png_apply_trns(frame, state);
    }
    if (png_type_equals(frame.type, "bKGD")) {
        return png_apply_bkgd(frame, state);
    }
    if (png_type_equals(frame.type, "pHYs")) {
        return png_apply_phys(frame, state);
    }
    if (png_type_equals(frame.type, "acTL")) {
        return png_apply_actl(frame, state);
    }
    if (png_type_equals(frame.type, "fcTL")) {
        return png_apply_fctl(frame, state);
    }
    if (png_type_equals(frame.type, "fdAT")) {
        return png_apply_fdat(frame, state);
    }
    if (png_is_colour_chunk(frame.type)) {
        return png_apply_colour(frame, state);
    }
    if (png_is_text_chunk(frame.type)) {
        return png_apply_text(frame, state);
    }
    return result::not_read;
}

void count(png_walk_state &state, result outcome) noexcept {
    switch (outcome) {
    case result::kept:
        break;
    case result::malformed:
        ++state.collected.ancillary_dropped_malformed;
        break;
    case result::not_read:
        ++state.collected.ancillary_not_read;
        break;
    }
}

} // namespace

void png_apply_ancillary(const png_frame &frame, png_walk_state &state) noexcept {
    if (!frame.crc_ok) {
        ++state.collected.ancillary_dropped_bad_crc;
        return;
    }
    count(state, apply_by_type(frame, state));
}

void png_drop_pending_before_palette(png_walk_state &state) noexcept {
    if (state.trns_before_palette) {
        state.collected.has_transparency = false;
        state.trns_data = {};
        state.trns_seen = false;
        state.trns_before_palette = false;
        ++state.collected.ancillary_dropped_malformed;
    }
    if (state.bkgd_before_palette) {
        state.collected.has_background = false;
        state.collected.background = {};
        state.bkgd_seen = false;
        state.bkgd_before_palette = false;
        ++state.collected.ancillary_dropped_malformed;
    }
}

} // namespace glintfx::image::detail
