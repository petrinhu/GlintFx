// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "compression/huffman_table.hpp"

// huffman_decode.hpp - one bit of a Huffman code, fed by the caller (IMG-INFLATE, RFC 1951 3.1.1:
// a code is read most significant bit first). The cursor keeps the walk between calls, so a code
// interrupted by "need input" resumes at the very bit where it stopped, with no buffered lookahead.

namespace glintfx::compression::detail {

enum class decode_flow : std::uint8_t {
    more,      // the cursor needs another bit
    symbol,    // a symbol was decoded into the output argument; the cursor is reset
    undefined, // no code of length up to 15 matches; the cursor is reset (the caller refuses)
};

struct huffman_cursor {
    std::uint32_t code = 0;   // the bits read so far
    std::uint32_t first = 0;  // first code of the current length
    std::uint32_t index = 0;  // symbols already passed by shorter codes
    std::uint32_t length = 1; // bits read so far, plus one
};

// Feeds `bit` (0 or 1) to the walk over `table`.
decode_flow feed_huffman_bit(huffman_cursor &cursor, const huffman_table &table, int bit,
                             std::uint16_t &symbol) noexcept;

} // namespace glintfx::compression::detail
