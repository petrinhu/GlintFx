// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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

// The PLTE data the decoder reads. A PLTE that reaches here has passed the palette rules, and
// the walk stops on any refusal before it. A tRNS is NOT stored here: png_apply_trns keeps its
// bytes on the accepted path only, and png_drop_pending_before_palette clears them (one source, so
// no refused tRNS can reach the decoder by the order of these calls).
void remember_palette(const png_frame &frame, png_walk_state &state) noexcept {
    if (png_type_equals(frame.type, "PLTE")) {
        state.plte_data = frame.data;
    }
}

} // namespace

void png_remember_chunk(const png_frame &frame, png_walk_state &state) noexcept {
    remember_first_idat(frame, state);
    remember_palette(frame, state);
}

} // namespace glintfx::image::detail
