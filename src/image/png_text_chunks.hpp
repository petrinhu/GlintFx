// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "image/png_ancillary_result.hpp"
#include "image/png_chunk_type.hpp"
#include "image/png_frame.hpp"
#include "image/png_walk_state.hpp"

// image/png_text_chunks.hpp - the text chunks of image/png_text.hpp: tEXt, zTXt and iTXt (PNG 3
// section 11.3.3). Each kept chunk goes to the caller's span, in file order, and nothing is
// decompressed. Internal to the library.

namespace glintfx::image::detail {

[[nodiscard]] bool png_is_text_chunk(const png_chunk_type &type) noexcept;
[[nodiscard]] png_ancillary_result png_apply_text(const png_frame &frame,
                                                  png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
