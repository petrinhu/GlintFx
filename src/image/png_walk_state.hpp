// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "image/png_collected.hpp"
#include "image/png_ihdr.hpp"

// image/png_walk_state.hpp - what the chunk walk knows so far, while it reads the file front to
// back. Each flag is set by the chunk that causes it, and the rules read them before accepting the
// next chunk. The walk keeps nothing after it returns: this state lives for one call. Internal to
// the library.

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
    // tRNS and bKGD kept before a PLTE: they are dropped and counted when the PLTE comes (the file
    // has a palette, so they belong after it: PNG 3 sections 11.3.1.1 and 11.3.4.1).
    bool trns_before_palette = false;
    bool bkgd_before_palette = false;
    // tRNS and bKGD kept after the PLTE, or with no PLTE: the "once" rule of each.
    bool trns_seen = false;
    bool bkgd_seen = false;
    // The fcTL that comes before the first IDAT is read only after an acTL that was kept; once
    // only.
    bool fctl_before_idat_seen = false;
    // Text chunks, written in file order into text_out; text_count counts every kept one, even past
    // the end of text_out (the caller gives an empty span to count).
    std::span<png_text_item> text_out{};
    std::size_t text_count = 0;
    // Everything the ancillary chunks kept, and the counters.
    png_collected collected{};
    // What the decoder reads from the file, as views into it: the offset of the first IDAT chunk
    // (0 while none is seen), the PLTE data, and the tRNS data. The tRNS bytes are set only by
    // png_apply_trns on the accepted path, and cleared with the flag by
    // png_drop_pending_before_palette, so trns_data is non-empty only when
    // collected.has_transparency is true.
    std::uint64_t first_idat_at = 0;
    std::span<const std::byte> plte_data{};
    std::span<const std::byte> trns_data{};
};

} // namespace glintfx::image::detail
