// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/inflate_codes.hpp"

#include "compression/deflate_format.hpp"
#include "compression/inflate_emit.hpp"
#include "compression/inflate_field.hpp"

// inflate_codes.cpp - the meaning of each decoded symbol (RFC 1951 section 3.2.5 and 3.2.6).

namespace glintfx::compression::detail {

namespace {

constexpr std::uint16_t k_code_285 = 285;
constexpr std::uint32_t k_length_of_code_285 = 258;

} // namespace

void dispatch_literal_symbol(inflate_state &state, std::uint16_t symbol) noexcept {
    constexpr std::uint16_t end_of_block = 256;
    constexpr std::uint16_t last_length_symbol = 285;
    if (symbol < end_of_block) {
        state.pending_literal = static_cast<std::uint8_t>(symbol);
        state.phase = inflate_phase::literal_emit;
        return;
    }
    if (symbol == end_of_block) {
        state.phase = inflate_phase::block_end;
        return;
    }
    if (symbol > last_length_symbol) {
        refuse(state, inflate_refusal::length_symbol_undefined);
        return;
    }
    const std::size_t index = symbol - (end_of_block + 1U);
    state.length_symbol = symbol;
    state.copy_remaining = k_deflate_length_base[index];
    start_field(state, k_deflate_length_extra[index], inflate_phase::length_extra_add);
}

void finish_length_extra(inflate_state &state) noexcept {
    state.copy_remaining += state.field_value;
    if (state.copy_remaining == k_length_of_code_285 && state.length_symbol != k_code_285) {
        // Only the code 285 gives length 258. Code 284 with extra bits 31 reaches it too (227 +
        // 31), and is refused as an undefined length (leader's decision of 04/12/26, D-WP1-0069).
        refuse(state, inflate_refusal::length_symbol_undefined);
        return;
    }
    state.cursor = huffman_cursor{};
    state.phase = inflate_phase::distance_symbol;
}

void dispatch_distance_symbol(inflate_state &state, std::uint16_t symbol) noexcept {
    if (symbol >= k_deflate_distance_symbols) {
        refuse(state, inflate_refusal::distance_symbol_undefined);
        return;
    }
    state.copy_distance = k_deflate_distance_base[symbol];
    start_field(state, k_deflate_distance_extra[symbol], inflate_phase::distance_extra_add);
}

void finish_distance_extra(inflate_state &state) noexcept {
    state.copy_distance += state.field_value;
    if (state.copy_distance > state.history) {
        refuse(state, inflate_refusal::distance_too_far_back);
        return;
    }
    state.phase = inflate_phase::copy;
}

void copy_one_byte(inflate_state &state, output_sink &sink) noexcept {
    constexpr auto mask = static_cast<std::uint32_t>(k_inflate_window_size - 1);
    const std::uint32_t from = (state.ring_position - state.copy_distance) & mask;
    const std::uint8_t value = state.window[from];
    --state.copy_remaining;
    emit_byte(state, sink, value);
}

} // namespace glintfx::compression::detail
