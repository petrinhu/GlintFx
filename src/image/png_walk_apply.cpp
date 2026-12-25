// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_walk_apply.hpp"

#include "image/png_ancillary.hpp"
#include "image/png_ihdr.hpp"
#include "image/png_plte.hpp"

namespace glintfx::image::detail {
namespace {

// IHDR: parsed, then the caller's limits (checked before any later chunk, as P-11 says).
std::optional<png_refusal> apply_ihdr(const png_frame &frame, const png_walk_options &options,
                                      png_walk_state &state) noexcept {
    const auto header = png_parse_ihdr(frame.data, frame.offset);
    if (!header) {
        return header.error();
    }
    state.header = *header;
    return png_check_ihdr_limits(*header, options, frame.offset);
}

// PLTE: checked against the IHDR that came before it.
std::optional<png_refusal> apply_plte(const png_frame &frame, png_walk_state &state) noexcept {
    const auto entries = png_check_plte(frame.data, state.header, frame.offset);
    if (!entries) {
        return entries.error();
    }
    state.palette_entries = *entries;
    png_drop_pending_before_palette(state);
    return std::nullopt;
}

// IDAT: the first one of an indexed image needs a PLTE before it (B-18, last branch).
std::optional<png_refusal> apply_idat(const png_frame &frame,
                                      const png_walk_state &state) noexcept {
    const bool indexed_without_palette = state.header.color_type == 3 && !state.plte_seen;
    if (!state.idat_seen && indexed_without_palette) {
        return png_refusal{png_refusal_code::parse_failure, "plte", frame.offset};
    }
    return std::nullopt;
}

// IEND: no data (B-19), and at least one IDAT before it (B-20). Then the walk is done.
std::optional<png_refusal> apply_iend(const png_frame &frame, png_walk_state &state) noexcept {
    if (!frame.data.empty()) {
        return png_refusal{png_refusal_code::parse_failure, "iend", frame.offset};
    }
    if (!state.idat_seen) {
        return png_refusal{png_refusal_code::parse_failure, "image_data_missing", frame.offset};
    }
    state.iend_seen = true;
    return std::nullopt;
}

} // namespace

std::optional<png_refusal> png_apply_chunk(const png_frame &frame, const png_walk_options &options,
                                           png_walk_state &state) noexcept {
    if (!png_type_is_critical(frame.type)) {
        png_apply_ancillary(frame, state);
        return std::nullopt;
    }
    if (png_type_equals(frame.type, "IHDR")) {
        return apply_ihdr(frame, options, state);
    }
    if (png_type_equals(frame.type, "PLTE")) {
        return apply_plte(frame, state);
    }
    if (png_type_equals(frame.type, "IDAT")) {
        return apply_idat(frame, state);
    }
    if (png_type_equals(frame.type, "IEND")) {
        return apply_iend(frame, state);
    }
    return std::nullopt;
}

} // namespace glintfx::image::detail
