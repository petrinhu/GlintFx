// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_phys.hpp"

#include <cstddef>

#include "image/png_be32.hpp"

namespace glintfx::image::detail {

png_ancillary_result png_apply_phys(const png_frame &frame, png_walk_state &state) noexcept {
    constexpr std::size_t k_phys_length = 9;
    constexpr std::size_t k_unit_at = 8;
    if (state.idat_seen || state.collected.has_physical_dimensions ||
        frame.data.size() != k_phys_length) {
        return png_ancillary_result::malformed;
    }
    const auto unit = std::to_integer<std::uint8_t>(frame.data[k_unit_at]);
    if (unit > 1U) {
        return png_ancillary_result::malformed;
    }
    state.collected.physical_dimensions.pixels_per_unit_x = png_be32(frame.data, 0);
    state.collected.physical_dimensions.pixels_per_unit_y = png_be32(frame.data, 4);
    state.collected.physical_dimensions.unit = unit;
    state.collected.has_physical_dimensions = true;
    return png_ancillary_result::kept;
}

} // namespace glintfx::image::detail
