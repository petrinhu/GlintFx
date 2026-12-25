// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "image/png_frame.hpp"
#include "image/png_walk_state.hpp"

// image/png_ancillary.hpp - the ancillary chunks of the walk (PNG 3 section 13.1): never a refusal.
// A chunk whose checksum is wrong is dropped and counted before anything else; the others go to
// their own subject, and each one counts once in one counter of image/png_info.hpp. Internal to the
// library.

namespace glintfx::image::detail {

// Applies one ancillary chunk to the state and counts it (ANCILLARY CHUNKS, image/png_info.hpp).
void png_apply_ancillary(const png_frame &frame, png_walk_state &state) noexcept;

// PLTE has come: the tRNS and bKGD kept before it are dropped and counted (PNG 3 section 11.3.1.1).
void png_drop_pending_before_palette(png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
