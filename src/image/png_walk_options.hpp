// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// image/png_walk_options.hpp - what the chunk walk is told by its caller, in the internal form. The
// public gltfx_png_read_options (image/png_info.hpp) maps onto it in commit 3; the walk never sees
// the public type, so commits 1 and 2 need no public header.

namespace glintfx::image::detail {

struct png_walk_options {
    // Widest and tallest image accepted, in pixels.
    std::uint32_t max_width = 0;
    std::uint32_t max_height = 0;
    // Most pixels in total, counted in 64 bits.
    std::uint64_t max_pixels = 0;
    // true: the CRC-32 of each chunk is checked; false: it is not read.
    bool verify_checksums = true;
};

} // namespace glintfx::image::detail
