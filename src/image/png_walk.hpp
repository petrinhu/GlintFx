// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "image/png_refusal.hpp"
#include "image/png_walk_options.hpp"
#include "image/png_walk_state.hpp"

// image/png_walk.hpp - THE CHUNK WALK of image/png_info.hpp, the internal entry point every public
// read goes through: the signature, then each chunk from byte 8 to IEND, in file order, stopping at
// the first refusal. It reads no image data. Internal to the library; the public functions are
// commit 3.

namespace glintfx::image::detail {

// Walks `file` with `options`, filling `state`. Succeeds when IEND was accepted (state.iend_seen is
// then true); otherwise returns the first refusal, with its ficha and byte_offset.
[[nodiscard]] std::expected<void, png_refusal> png_walk_file(std::span<const std::byte> file,
                                                             const png_walk_options &options,
                                                             png_walk_state &state) noexcept;

} // namespace glintfx::image::detail
