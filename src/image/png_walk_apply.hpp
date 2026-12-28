// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <optional>

#include "image/png_frame.hpp"
#include "image/png_refusal.hpp"
#include "image/png_walk_options.hpp"
#include "image/png_walk_state.hpp"

// image/png_walk_apply.hpp - what an accepted chunk does to the walk: IHDR is parsed and checked
// against the caller's limits, PLTE is checked against the IHDR, the first IDAT checks the palette
// of an indexed image, and IEND ends the walk. Ancillary chunks do nothing here (commit 2 adds
// their rules). Internal.

namespace glintfx::image::detail {

// Applies `frame` to `state`. Empty when the chunk is accepted; the refusal otherwise.
[[nodiscard]] std::optional<png_refusal> png_apply_chunk(const png_frame &frame,
                                                         const png_walk_options &options,
                                                         png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
