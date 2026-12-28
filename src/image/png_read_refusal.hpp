// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "glintfx/core/err.hpp"
#include "image/png_refusal.hpp"

// image/png_read_refusal.hpp - the walk's internal refusal (image/png_refusal.hpp) as the public
// error of the library: the code maps one to one, the token is the rejected value and the offset is
// the byte offset (the fichas of image/png_info.hpp). Internal to the library.

namespace glintfx::image::detail {

[[nodiscard]] gltfx_err refusal_to_err(const png_refusal &refusal) noexcept;

} // namespace glintfx::image::detail
