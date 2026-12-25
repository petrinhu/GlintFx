// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "glintfx/image/png_info.hpp"
#include "image/png_walk_options.hpp"

// image/png_read_options.hpp - the caller's limits (gltfx_png_read_options, image/png_info.hpp) as
// the walk's own options. Field by field, nothing else: the walk never sees a public type. Internal
// to the library.

namespace glintfx::image::detail {

inline png_walk_options to_walk_options(const gltfx_png_read_options &options) noexcept {
    return png_walk_options{options.max_width, options.max_height, options.max_pixels,
                            options.verify_checksums};
}

} // namespace glintfx::image::detail
