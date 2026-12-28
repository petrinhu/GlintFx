// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "image/png_ancillary_result.hpp"
#include "image/png_chunk_type.hpp"
#include "image/png_frame.hpp"
#include "image/png_walk_state.hpp"

// image/png_colour_chunks.hpp - the colour chunks of image/png_color.hpp: cICP, iCCP, sRGB, gAMA,
// cHRM, sBIT, mDCV and cLLI. Each is kept only before PLTE and before the first IDAT, once, and
// keeps its own rule (PNG 3 section 11.3.2). Internal to the library.

namespace glintfx::image::detail {

[[nodiscard]] bool png_is_colour_chunk(const png_chunk_type &type) noexcept;
[[nodiscard]] png_ancillary_result png_apply_colour(const png_frame &frame,
                                                    png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
