// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/inflate_dynamic_header.hpp"

#include "compression/inflate_dynamic_tables.hpp"
#include "compression/inflate_field.hpp"

// inflate_dynamic_header.cpp - the transitions of a dynamic block's header (RFC 1951
// section 3.2.7).

namespace glintfx::compression::detail {

void split_dynamic_counts(inflate_state &state) noexcept {
    const std::uint32_t value = state.field_value;
    state.hlit = (value & 31U) + 257U;
    state.hdist = ((value >> 5U) & 31U) + 1U;
    state.hclen = (value >> 10U) + 4U;
    if (state.hlit > k_deflate_literal_length_symbols) {
        refuse(state, inflate_refusal::literal_length_count);
        return;
    }
    if (state.hdist > k_deflate_distance_symbols) {
        refuse(state, inflate_refusal::distance_count);
        return;
    }
    state.codelength_lengths.fill(0);
    state.codelength_index = 0;
    start_field(state, 3, inflate_phase::codelength_store);
}

void store_codelength(inflate_state &state) noexcept {
    const std::uint8_t symbol = k_deflate_code_length_order[state.codelength_index];
    state.codelength_lengths[symbol] = static_cast<std::uint8_t>(state.field_value);
    ++state.work_units;
    ++state.codelength_index;
    if (state.codelength_index < state.hclen) {
        start_field(state, 3, inflate_phase::codelength_store);
        return;
    }
    build_codelength_table(state);
}

void apply_codelength_symbol(inflate_state &state, std::uint16_t symbol) noexcept {
    constexpr std::uint16_t repeat_previous = 16;
    constexpr std::uint16_t repeat_zero_short = 17;
    if (symbol < repeat_previous) {
        state.lengths[state.lengths_index] = static_cast<std::uint8_t>(symbol);
        ++state.lengths_index;
        ++state.work_units;
        return;
    }
    state.repeat_symbol = static_cast<std::uint8_t>(symbol);
    if (symbol == repeat_previous) {
        start_field(state, 2, inflate_phase::repeat_apply);
    } else if (symbol == repeat_zero_short) {
        start_field(state, 3, inflate_phase::repeat_apply);
    } else {
        start_field(state, 7, inflate_phase::repeat_apply);
    }
}

void apply_repeat(inflate_state &state) noexcept {
    constexpr std::uint8_t repeat_previous = 16;
    constexpr std::uint32_t zero_repeat_base = 3;
    constexpr std::uint32_t zero_long_repeat_base = 11;
    const bool copy_previous = state.repeat_symbol == repeat_previous;
    if (copy_previous && state.lengths_index == 0) {
        refuse(state, inflate_refusal::repeat_without_previous);
        return;
    }
    const std::uint32_t base = state.repeat_symbol == 18 ? zero_long_repeat_base : zero_repeat_base;
    const std::uint32_t count = base + state.field_value;
    const std::uint32_t total = state.hlit + state.hdist;
    if (state.lengths_index + count > total) {
        refuse(state, inflate_refusal::repeat_past_end);
        return;
    }
    const std::uint8_t value = copy_previous ? state.lengths[state.lengths_index - 1] : 0;
    for (std::uint32_t index = 0; index < count; ++index) {
        state.lengths[state.lengths_index] = value;
        ++state.lengths_index;
    }
    state.work_units += count;
    state.phase = inflate_phase::codelength_symbol;
}

} // namespace glintfx::compression::detail
