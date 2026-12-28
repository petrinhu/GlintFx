// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/huffman_decode.hpp"

// huffman_decode.cpp - the canonical walk of huffman_decode.hpp, bit by bit (the walk of zlib's
// puff.c, restated here from RFC 1951 section 3.2.2). A code is a symbol when the bits read so far
// fall inside the range of codes of the current length.

namespace glintfx::compression::detail {

decode_flow feed_huffman_bit(huffman_cursor &cursor, const huffman_table &table, int bit,
                             std::uint16_t &symbol) noexcept {
    cursor.code |= static_cast<std::uint32_t>(bit);
    const auto count = static_cast<std::int32_t>(table.counts[cursor.length]);
    const auto offset =
        static_cast<std::int32_t>(cursor.code) - static_cast<std::int32_t>(cursor.first);
    if (offset < count) {
        symbol = table.symbols[cursor.index + static_cast<std::uint32_t>(offset)];
        cursor = huffman_cursor{};
        return decode_flow::symbol;
    }
    cursor.index += static_cast<std::uint32_t>(count);
    cursor.first = (cursor.first + static_cast<std::uint32_t>(count)) << 1;
    cursor.code <<= 1;
    ++cursor.length;
    if (cursor.length > k_huffman_max_bits) {
        cursor = huffman_cursor{};
        return decode_flow::undefined;
    }
    return decode_flow::more;
}

} // namespace glintfx::compression::detail
