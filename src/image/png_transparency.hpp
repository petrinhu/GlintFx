// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "image/png_ancillary_result.hpp"
#include "image/png_frame.hpp"
#include "image/png_walk_state.hpp"

// image/png_transparency.hpp - the tRNS chunk (PNG 3 section 11.3.1.1): once, before the first
// IDAT; before a PLTE it is pending, and PLTE drops it (image/png_ancillary.hpp). Internal to the
// library.

namespace glintfx::image::detail {

[[nodiscard]] png_ancillary_result png_apply_trns(const png_frame &frame,
                                                  png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
