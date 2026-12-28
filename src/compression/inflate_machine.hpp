// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "compression/bit_reader.hpp"
#include "compression/byte_source.hpp"
#include "compression/fixed_huffman.hpp"
#include "compression/huffman_decode.hpp"
#include "compression/inflate_block_header.hpp"
#include "compression/inflate_codes.hpp"
#include "compression/inflate_dynamic_header.hpp"
#include "compression/inflate_dynamic_tables.hpp"
#include "compression/inflate_emit.hpp"
#include "compression/inflate_field.hpp"
#include "compression/inflate_state.hpp"
#include "compression/output_sink.hpp"
#include "compression/zlib_envelope.hpp"

// inflate_machine.hpp - the driver of the inflate (IMG-INFLATE, section 2.1). Each step either
// consumes one bit or byte of input, writes one byte of output, or changes phase. Calls return
// need_input or output_full with the state saved in the phase, so the next call resumes at the same
// bit. The source is a compile-time concept (GL-19): no virtual call, no pointer kept between
// calls.

namespace glintfx::compression::detail {

enum class step_flow : std::uint8_t { advance, need_input, output_full, done, refused };

enum class symbol_pull : std::uint8_t { found, undefined, need_input };

inline const huffman_table &literal_table_for(const inflate_state &state) noexcept {
    return state.fixed_block ? k_fixed_literal_table : state.literal_table;
}

inline const huffman_table &distance_table_for(const inflate_state &state) noexcept {
    return state.fixed_block ? k_fixed_distance_table : state.distance_table;
}

// Feeds bits to the walk over `table` until a symbol, an undefined code, or a missing bit.
template <inflate_byte_source Source>
symbol_pull pull_symbol(inflate_state &state, Source &source, const huffman_table &table,
                        std::uint16_t &symbol) noexcept {
    for (;;) {
        const int bit = pull_bit(state.bits, source);
        if (bit == k_bit_need_input) {
            return symbol_pull::need_input;
        }
        const decode_flow flow = feed_huffman_bit(state.cursor, table, bit, symbol);
        if (flow == decode_flow::symbol) {
            return symbol_pull::found;
        }
        if (flow == decode_flow::undefined) {
            return symbol_pull::undefined;
        }
    }
}

// Phase read_field: reads the bits of the field, least significant first, then goes to its next
// phase.
template <inflate_byte_source Source>
step_flow step_field(inflate_state &state, Source &source) noexcept {
    while (state.field_have < state.field_need) {
        const int bit = pull_bit(state.bits, source);
        if (bit == k_bit_need_input) {
            return step_flow::need_input;
        }
        state.field_value |= static_cast<std::uint32_t>(bit) << state.field_have;
        ++state.field_have;
    }
    state.phase = state.field_next;
    return step_flow::advance;
}

// Phase stored_copy: one byte per step, checked for room before the byte is taken from the input.
template <inflate_byte_source Source>
step_flow step_stored(inflate_state &state, Source &source, output_sink &sink) noexcept {
    if (state.stored_remaining == 0) {
        state.phase = inflate_phase::block_end;
        return step_flow::advance;
    }
    if (sink.full()) {
        return step_flow::output_full;
    }
    const int value = pull_whole_byte(state.bits, source);
    if (value == k_bit_need_input) {
        return step_flow::need_input;
    }
    emit_byte(state, sink, static_cast<std::uint8_t>(value));
    --state.stored_remaining;
    return step_flow::advance;
}

template <inflate_byte_source Source>
step_flow step_literal(inflate_state &state, Source &source) noexcept {
    std::uint16_t symbol = 0;
    switch (pull_symbol(state, source, literal_table_for(state), symbol)) {
    case symbol_pull::need_input:
        return step_flow::need_input;
    case symbol_pull::undefined:
        refuse(state, inflate_refusal::length_symbol_undefined);
        return step_flow::advance;
    case symbol_pull::found:
        dispatch_literal_symbol(state, symbol);
        return step_flow::advance;
    }
    return step_flow::refused;
}

template <inflate_byte_source Source>
step_flow step_distance(inflate_state &state, Source &source) noexcept {
    std::uint16_t symbol = 0;
    switch (pull_symbol(state, source, distance_table_for(state), symbol)) {
    case symbol_pull::need_input:
        return step_flow::need_input;
    case symbol_pull::undefined:
        refuse(state, inflate_refusal::distance_symbol_undefined);
        return step_flow::advance;
    case symbol_pull::found:
        dispatch_distance_symbol(state, symbol);
        return step_flow::advance;
    }
    return step_flow::refused;
}

// Phase codelength_symbol: decodes one code length symbol with the code length table.
template <inflate_byte_source Source>
step_flow step_codelength(inflate_state &state, Source &source) noexcept {
    if (state.lengths_index == state.hlit + state.hdist) {
        state.phase = inflate_phase::tables_build;
        return step_flow::advance;
    }
    std::uint16_t symbol = 0;
    switch (pull_symbol(state, source, state.codelength_table, symbol)) {
    case symbol_pull::need_input:
        return step_flow::need_input;
    case symbol_pull::undefined:
        refuse(state, inflate_refusal::code_incomplete);
        return step_flow::advance;
    case symbol_pull::found:
        apply_codelength_symbol(state, symbol);
        return step_flow::advance;
    }
    return step_flow::refused;
}

// Phase literal_emit: writes the pending literal when the output has room.
inline step_flow step_literal_emit(inflate_state &state, output_sink &sink) noexcept {
    if (sink.full()) {
        return step_flow::output_full;
    }
    emit_byte(state, sink, state.pending_literal);
    state.phase = inflate_phase::literal_symbol;
    return step_flow::advance;
}

// Phase copy: one byte of the current match per step.
inline step_flow step_copy(inflate_state &state, output_sink &sink) noexcept {
    if (state.copy_remaining == 0) {
        state.phase = inflate_phase::literal_symbol;
        return step_flow::advance;
    }
    if (sink.full()) {
        return step_flow::output_full;
    }
    copy_one_byte(state, sink);
    return step_flow::advance;
}

// The pure phases that build headers and tables: no input is read and no output is written.
inline void step_pure_header(inflate_state &state) noexcept {
    switch (state.phase) {
    case inflate_phase::block_header:
        decode_block_header(state);
        break;
    case inflate_phase::stored_align:
        begin_stored_block(state);
        break;
    case inflate_phase::stored_length_check:
        check_stored_length(state);
        break;
    case inflate_phase::dynamic_counts:
        split_dynamic_counts(state);
        break;
    case inflate_phase::codelength_store:
        store_codelength(state);
        break;
    case inflate_phase::repeat_apply:
        apply_repeat(state);
        break;
    case inflate_phase::tables_build:
        build_dynamic_tables(state);
        break;
    case inflate_phase::zlib_cmf_check:
        check_zlib_cmf(state);
        break;
    case inflate_phase::zlib_flg_check:
        check_zlib_flag(state);
        break;
    default:
        break;
    }
}

// The pure phases that close a symbol or a block, and the terminal ones.
inline step_flow step_pure_symbol(inflate_state &state) noexcept {
    switch (state.phase) {
    case inflate_phase::length_extra_add:
        finish_length_extra(state);
        break;
    case inflate_phase::distance_extra_add:
        finish_distance_extra(state);
        break;
    case inflate_phase::block_end:
        finish_block(state);
        break;
    case inflate_phase::zlib_adler_check:
        check_zlib_adler(state);
        break;
    case inflate_phase::done:
        return step_flow::done;
    case inflate_phase::refused:
        return step_flow::refused;
    default:
        break;
    }
    return step_flow::advance;
}

inline step_flow step_pure(inflate_state &state) noexcept {
    step_pure_header(state);
    return step_pure_symbol(state);
}

// Routes the current phase to the step that owns its inputs and outputs.
template <inflate_byte_source Source>
step_flow step(inflate_state &state, Source &source, output_sink &sink) noexcept {
    switch (state.phase) {
    case inflate_phase::read_field:
        return step_field(state, source);
    case inflate_phase::codelength_symbol:
        return step_codelength(state, source);
    case inflate_phase::literal_symbol:
        return step_literal(state, source);
    case inflate_phase::distance_symbol:
        return step_distance(state, source);
    case inflate_phase::stored_copy:
        return step_stored(state, source, sink);
    case inflate_phase::literal_emit:
        return step_literal_emit(state, sink);
    case inflate_phase::copy:
        return step_copy(state, sink);
    default:
        return step_pure(state);
    }
}

inline inflate_status to_status(step_flow flow) noexcept {
    switch (flow) {
    case step_flow::need_input:
        return inflate_status::need_input;
    case step_flow::output_full:
        return inflate_status::output_full;
    case step_flow::done:
        return inflate_status::done;
    case step_flow::refused:
    case step_flow::advance:
        break;
    }
    return inflate_status::refused;
}

// Decodes from `source` into `out` until the call stops: done, refused, need input, or a full
// output.
template <inflate_byte_source Source>
[[nodiscard]] inflate_result inflate_run(inflate_state &state, Source &source,
                                         std::span<std::byte> out) noexcept {
    output_sink sink{out, 0};
    for (;;) {
        const step_flow flow = step(state, source, sink);
        if (flow != step_flow::advance) {
            return {to_status(flow), sink.used};
        }
    }
}

} // namespace glintfx::compression::detail
