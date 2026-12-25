// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

// huffman_table.hpp - a canonical Huffman code, built from code lengths alone (RFC 1951 section
// 3.2.2). The table holds the number of codes of each length and the symbols in canonical order,
// which is all the bit-by-bit decoder of huffman_decode.hpp needs: no lookup table of 2^15 entries.
//
// The fit of the set is classified here, once, so the caller maps each class to its own refusal:
// the only incomplete sets a stream may use are the empty set and the set of one 1-bit code.

namespace glintfx::compression::detail {

inline constexpr std::size_t k_huffman_max_symbols = 288;
inline constexpr std::uint32_t k_huffman_max_bits = 15;

struct huffman_table {
    std::array<std::uint16_t, 16> counts{}; // counts[length]: codes of that length
    std::array<std::uint16_t, k_huffman_max_symbols> symbols{}; // symbols in canonical order
};

enum class table_fit : std::uint8_t {
    complete,
    empty,
    single_bit_code,
    incomplete,
    oversubscribed,
    invalid_length, // a length above k_huffman_max_bits: refused before any table write
};

constexpr void count_code_lengths(huffman_table &table,
                                  std::span<const std::uint8_t> lengths) noexcept {
    for (const std::uint8_t length : lengths) {
        ++table.counts[length];
    }
}

// Canonical order: shorter codes first, then by symbol value within a length (RFC 1951 3.2.2).
constexpr void place_symbols(huffman_table &table, std::span<const std::uint8_t> lengths) noexcept {
    std::array<std::uint16_t, 16> offsets{};
    for (std::uint32_t length = 1; length < k_huffman_max_bits; ++length) {
        offsets[length + 1] = static_cast<std::uint16_t>(offsets[length] + table.counts[length]);
    }
    for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol) {
        const std::uint8_t length = lengths[symbol];
        if (length != 0) {
            table.symbols[offsets[length]++] = static_cast<std::uint16_t>(symbol);
        }
    }
}

// Kraft check: `left` is the number of unused code slots as the lengths go down.
constexpr table_fit classify_fit(const huffman_table &table) noexcept {
    std::int32_t left = 1;
    std::uint32_t codes = 0;
    for (std::uint32_t length = 1; length <= k_huffman_max_bits; ++length) {
        left = left * 2 - table.counts[length];
        codes += table.counts[length];
        if (left < 0) {
            return table_fit::oversubscribed;
        }
    }
    if (codes == 0) {
        return table_fit::empty;
    }
    if (left == 0) {
        return table_fit::complete;
    }
    if (codes == 1 && table.counts[1] == 1) {
        return table_fit::single_bit_code;
    }
    return table_fit::incomplete;
}

// Builds `table` from `lengths` (one length per symbol, 0 for an absent symbol) and returns its
// fit. More symbols than the alphabet holds is refused as oversubscribed, never written past.
// True when some length cannot index the 16-slot counts array (a byte can hold up to 255).
constexpr bool has_length_above_max(std::span<const std::uint8_t> lengths) noexcept {
    for (const std::uint8_t length : lengths) {
        if (length > k_huffman_max_bits) {
            return true;
        }
    }
    return false;
}

constexpr table_fit build_huffman_table(huffman_table &table,
                                        std::span<const std::uint8_t> lengths) noexcept {
    if (lengths.size() > k_huffman_max_symbols) {
        return table_fit::oversubscribed;
    }
    if (has_length_above_max(lengths)) {
        return table_fit::invalid_length;
    }
    table = huffman_table{};
    count_code_lengths(table, lengths);
    place_symbols(table, lengths);
    return classify_fit(table);
}

} // namespace glintfx::compression::detail
