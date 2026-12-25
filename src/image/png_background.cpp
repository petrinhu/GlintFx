// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_background.hpp"

#include <cstddef>

#include "image/png_be16.hpp"
#include "image/png_sample_mask.hpp"

namespace glintfx::image::detail {
namespace {

// Reads the bKGD data for the colour type, each sample masked to the bit depth. An indexed image
// takes one index below the number of PLTE entries (checked here only once the PLTE is known).
bool read_background(const png_walk_state &state, std::span<const std::byte> data,
                     png_background_data &out) noexcept {
    const auto mask = png_sample_mask(state.header.depth);
    switch (state.header.color_type) {
    case 0:
    case 4:
        if (data.size() != 2) {
            return false;
        }
        out.gray = static_cast<std::uint16_t>(png_be16(data, 0) & mask);
        return true;
    case 2:
    case 6:
        if (data.size() != 6) {
            return false;
        }
        out.red = static_cast<std::uint16_t>(png_be16(data, 0) & mask);
        out.green = static_cast<std::uint16_t>(png_be16(data, 2) & mask);
        out.blue = static_cast<std::uint16_t>(png_be16(data, 4) & mask);
        return true;
    case 3:
        if (data.size() != 1) {
            return false;
        }
        out.palette_index = std::to_integer<std::uint8_t>(data[0]);
        return !state.plte_seen || out.palette_index < state.palette_entries;
    default:
        return false;
    }
}

} // namespace

png_ancillary_result png_apply_bkgd(const png_frame &frame, png_walk_state &state) noexcept {
    if (state.idat_seen || state.bkgd_seen) {
        return png_ancillary_result::malformed;
    }
    png_background_data value{};
    if (!read_background(state, frame.data, value)) {
        return png_ancillary_result::malformed;
    }
    state.collected.background = value;
    state.collected.has_background = true;
    state.bkgd_seen = true;
    if (!state.plte_seen) {
        state.bkgd_before_palette = true;
    }
    return png_ancillary_result::kept;
}

} // namespace glintfx::image::detail
