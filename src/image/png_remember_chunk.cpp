// SPDX-License-Identifier: AGPL-3.0-or-later
#include "image/png_remember_chunk.hpp"

#include "image/png_chunk_type.hpp"

namespace glintfx::image::detail {

namespace {

// The first IDAT offset is kept once: offset 0 is the signature, so 0 means none yet.
void remember_first_idat(const png_frame &frame, png_walk_state &state) noexcept {
    if (state.first_idat_at == 0 && png_type_equals(frame.type, "IDAT")) {
        state.first_idat_at = frame.offset;
    }
}

// A tRNS kept before the PLTE is dropped when the PLTE comes (PNG 3, section 11.3.1.1).
void remember_palette(const png_frame &frame, png_walk_state &state) noexcept {
    if (png_type_equals(frame.type, "PLTE")) {
        state.plte_data = frame.data;
        if (state.trns_before_palette) {
            state.trns_data = {};
        }
    }
}

void remember_transparency(const png_frame &frame, png_walk_state &state) noexcept {
    if (png_type_equals(frame.type, "tRNS")) {
        state.trns_data = frame.data;
    }
}

} // namespace

void png_remember_chunk(const png_frame &frame, png_walk_state &state) noexcept {
    remember_first_idat(frame, state);
    remember_palette(frame, state);
    remember_transparency(frame, state);
}

} // namespace glintfx::image::detail
