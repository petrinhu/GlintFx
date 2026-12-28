// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "image/png_ancillary_result.hpp"
#include "image/png_frame.hpp"
#include "image/png_walk_state.hpp"

// image/png_phys.hpp - the pHYs chunk (PNG 3 section 11.3.4.3): once, before the first IDAT, 9
// bytes, unit 0 or 1; the pixels per unit are kept as stored. Internal to the library.

namespace glintfx::image::detail {

[[nodiscard]] png_ancillary_result png_apply_phys(const png_frame &frame,
                                                  png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
