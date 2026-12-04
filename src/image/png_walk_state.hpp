// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "image/png_ihdr.hpp"

// image/png_walk_state.hpp - what the chunk walk knows so far, while it reads the file front to
// back. Each flag is set by the chunk that causes it, and the order rules read them before
// accepting the next chunk. The walk keeps nothing after it returns: this state lives for one call.
// Internal to the library.

namespace glintfx::image::detail {

struct png_walk_state {
    // IHDR, once accepted: it is always the first chunk, and once only.
    bool ihdr_seen = false;
    png_header header{};
    // PLTE, once accepted, and how many entries it holds.
    bool plte_seen = false;
    std::uint64_t palette_entries = 0;
    // IDAT: whether one was seen, and whether a run of them was ended by another chunk (PNG 3
    // section 5.6).
    bool idat_seen = false;
    bool idat_run_ended = false;
    // IEND, once read: the walk is done and nothing after it is read.
    bool iend_seen = false;
    // The bytes the walk has read, counted per chunk (the work counter of P-50).
    std::uint64_t work = 0;
};

} // namespace glintfx::image::detail
