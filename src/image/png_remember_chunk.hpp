// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "image/png_frame.hpp"
#include "image/png_walk_state.hpp"

// image/png_remember_chunk.hpp - keeps what the decoder reads from an accepted chunk: the first
// IDAT offset, the PLTE data and the tRNS data (IMG-PNG, ordem 2.2). Called by the walk once per
// accepted chunk, after the order and the rules have accepted it. Internal to the library.

namespace glintfx::image::detail {

void png_remember_chunk(const png_frame &frame, png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
