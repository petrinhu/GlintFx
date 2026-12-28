// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/inflate_dynamic_tables.hpp"

#include <span>

#include "compression/huffman_table.hpp"

// inflate_dynamic_tables.cpp - the fit rules of RFC 1951 section 3.2.7, checked after each table is
// built. Each build costs its counts (16) and its symbols, as D-WP1-0061 counts them.

namespace glintfx::compression::detail {

namespace {

inflate_refusal literal_refusal(table_fit fit, bool has_end_of_block) noexcept {
    switch (fit) {
    case table_fit::complete:
    case table_fit::single_bit_code:
        return has_end_of_block ? inflate_refusal::none : inflate_refusal::end_of_block_missing;
    case table_fit::empty:
        return inflate_refusal::end_of_block_missing;
    case table_fit::incomplete:
        return inflate_refusal::code_incomplete;
    case table_fit::oversubscribed:
    case table_fit::invalid_length:
        return inflate_refusal::code_oversubscribed;
    }
    return inflate_refusal::code_oversubscribed;
}

inflate_refusal distance_refusal(table_fit fit) noexcept {
    switch (fit) {
    case table_fit::complete:
    case table_fit::single_bit_code:
    case table_fit::empty:
        return inflate_refusal::none;
    case table_fit::incomplete:
        return inflate_refusal::code_incomplete;
    case table_fit::oversubscribed:
    case table_fit::invalid_length:
        return inflate_refusal::code_oversubscribed;
    }
    return inflate_refusal::code_oversubscribed;
}

} // namespace

void build_codelength_table(inflate_state &state) noexcept {
    state.work_units += k_deflate_code_length_symbols + 16;
    const table_fit fit = build_huffman_table(state.codelength_table, state.codelength_lengths);
    if (fit == table_fit::complete) {
        state.lengths_index = 0;
        state.phase = inflate_phase::codelength_symbol;
        return;
    }
    refuse(state, fit == table_fit::oversubscribed ? inflate_refusal::code_oversubscribed
                                                   : inflate_refusal::code_incomplete);
}

void build_dynamic_tables(inflate_state &state) noexcept {
    const std::span<const std::uint8_t> literal_lengths(state.lengths.data(), state.hlit);
    const std::span<const std::uint8_t> distance_lengths(state.lengths.data() + state.hlit,
                                                         state.hdist);
    state.work_units += state.hlit + 16;
    const table_fit literal_fit = build_huffman_table(state.literal_table, literal_lengths);
    state.work_units += state.hdist + 16;
    const table_fit distance_fit = build_huffman_table(state.distance_table, distance_lengths);

    const bool has_end_of_block = state.lengths[256] != 0;
    inflate_refusal refusal = literal_refusal(literal_fit, has_end_of_block);
    if (refusal == inflate_refusal::none) {
        refusal = distance_refusal(distance_fit);
    }
    if (refusal != inflate_refusal::none) {
        refuse(state, refusal);
        return;
    }
    state.fixed_block = false;
    state.cursor = huffman_cursor{};
    state.phase = inflate_phase::literal_symbol;
}

} // namespace glintfx::compression::detail
