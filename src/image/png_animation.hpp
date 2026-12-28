// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "image/png_ancillary_result.hpp"
#include "image/png_frame.hpp"
#include "image/png_walk_state.hpp"

// image/png_animation.hpp - the APNG chunks (PNG 3 section 11.3.6): acTL, fcTL and fdAT. This
// version checks their lengths, their fixed fields and the frame inside IHDR, and does not check
// the sequence numbers or the frame count (a declared limit). Internal to the library.

namespace glintfx::image::detail {

[[nodiscard]] png_ancillary_result png_apply_actl(const png_frame &frame,
                                                  png_walk_state &state) noexcept;
[[nodiscard]] png_ancillary_result png_apply_fctl(const png_frame &frame,
                                                  png_walk_state &state) noexcept;
[[nodiscard]] png_ancillary_result png_apply_fdat(const png_frame &frame,
                                                  const png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
