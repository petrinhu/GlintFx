// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/inflate_block_header.hpp"

#include "compression/inflate_field.hpp"

// inflate_block_header.cpp - the header transitions of RFC 1951 section 3.2.3 and 3.2.4.

namespace glintfx::compression::detail {

void decode_block_header(inflate_state &state) noexcept {
    constexpr std::uint32_t stored = 0;
    constexpr std::uint32_t fixed = 1;
    constexpr std::uint32_t dynamic = 2;
    state.last_block = (state.field_value & 1U) != 0;
    const std::uint32_t type = (state.field_value >> 1U) & 3U;
    state.fixed_block = type == fixed;
    if (type == stored) {
        state.phase = inflate_phase::stored_align;
    } else if (type == fixed) {
        state.cursor = huffman_cursor{};
        state.phase = inflate_phase::literal_symbol;
    } else if (type == dynamic) {
        start_field(state, 14, inflate_phase::dynamic_counts);
    } else {
        refuse(state, inflate_refusal::block_type_reserved);
    }
}

void begin_stored_block(inflate_state &state) noexcept {
    state.bits.remaining = 0;
    state.bits.current = 0;
    start_field(state, 32, inflate_phase::stored_length_check);
}

void check_stored_length(inflate_state &state) noexcept {
    const std::uint32_t length = state.field_value & 0xFFFFU;
    const std::uint32_t complement = (state.field_value >> 16U) ^ 0xFFFFU;
    if (length != complement) {
        refuse(state, inflate_refusal::stored_length_mismatch);
        return;
    }
    state.stored_remaining = length;
    state.phase = length == 0 ? inflate_phase::block_end : inflate_phase::stored_copy;
}

void finish_block(inflate_state &state) noexcept {
    if (state.last_block) {
        if (state.zlib_wrapped) {
            // The trailer starts on a byte boundary: the unread bits of the last byte are dropped.
            state.bits.remaining = 0;
            state.bits.current = 0;
            start_field(state, 32, inflate_phase::zlib_adler_check);
        } else {
            state.phase = inflate_phase::done;
        }
        return;
    }
    start_field(state, 3, inflate_phase::block_header);
}

} // namespace glintfx::compression::detail
