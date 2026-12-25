// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "compression/huffman_table.hpp"

// fixed_huffman.hpp - the fixed Huffman codes of RFC 1951 section 3.2.6, built at compile time from
// their code lengths. A block of type 01 uses these tables with no construction at run time, so it
// spends no table work (D-WP1-0061).

namespace glintfx::compression::detail {

constexpr huffman_table make_fixed_literal_table() noexcept {
    std::array<std::uint8_t, 288> lengths{};
    for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol) {
        if (symbol >= 144 && symbol <= 255) {
            lengths[symbol] = 9;
        } else if (symbol >= 256 && symbol <= 279) {
            lengths[symbol] = 7;
        } else {
            lengths[symbol] = 8; // 0 to 143 and 280 to 287
        }
    }
    huffman_table table{};
    static_cast<void>(build_huffman_table(table, lengths));
    return table;
}

// The 32 distance codes of the fixed block (30 and 31 are present in the code, and refused later).
constexpr huffman_table make_fixed_distance_table() noexcept {
    std::array<std::uint8_t, 32> lengths{};
    lengths.fill(5);
    huffman_table table{};
    static_cast<void>(build_huffman_table(table, lengths));
    return table;
}

inline constexpr huffman_table k_fixed_literal_table = make_fixed_literal_table();
inline constexpr huffman_table k_fixed_distance_table = make_fixed_distance_table();

static_assert(classify_fit(k_fixed_literal_table) == table_fit::complete);
static_assert(classify_fit(k_fixed_distance_table) == table_fit::complete);

} // namespace glintfx::compression::detail
