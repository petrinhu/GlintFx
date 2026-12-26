// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "compression/adler32.hpp"
#include "compression/bit_reader.hpp"
#include "compression/deflate_format.hpp"
#include "compression/huffman_decode.hpp"
#include "compression/huffman_table.hpp"

// inflate_state.hpp - the state of the inflate between calls (IMG-INFLATE, section 2.1). Fixed
// size: the window, the tables of the current block and the walk of the current step, with no
// pointer into memory the caller owns, so a call resumes exactly where the last one stopped.
// Trivially destructible and nothrow default constructible, checked in the tests.

namespace glintfx::compression::detail {

enum class inflate_status : std::uint8_t { done, need_input, output_full, refused };

// One enumerator per refusal of D-W8-1876 (plus the table ones of IMG-INFLATE), named after the
// rule.
enum class inflate_refusal : std::uint8_t {
    none,
    block_type_reserved,
    stored_length_mismatch,
    literal_length_count,
    distance_count,
    repeat_without_previous,
    repeat_past_end,
    code_oversubscribed,
    code_incomplete,
    end_of_block_missing,
    length_symbol_undefined,
    distance_symbol_undefined,
    distance_too_far_back,
    zlib_compression_method,
    zlib_window_size,
    zlib_header_check,
    zlib_preset_dictionary,
    adler32_mismatch,
};

// Where the walk stands. Each phase does one bounded unit and names the next phase.
enum class inflate_phase : std::uint8_t {
    read_field,          // reads field_need bits into field_value, then goes to field_next
    block_header,        // decodes BFINAL and BTYPE from the field
    stored_align,        // discards the partial byte; reads LEN and NLEN as one 32-bit field
    stored_length_check, // checks NLEN against LEN
    stored_copy,         // copies stored bytes one by one
    dynamic_counts,      // splits HLIT, HDIST, HCLEN from the 14-bit field
    codelength_store,    // stores one code length code length
    codelength_symbol,   // decodes one code length symbol, or ends the lengths
    repeat_apply,        // applies a repeat symbol 16, 17 or 18
    tables_build,        // builds the dynamic literal and distance tables
    literal_symbol,      // decodes a literal/length symbol
    literal_emit,        // writes the pending literal
    length_extra_add,    // adds the length extra bits
    distance_symbol,     // decodes a distance symbol
    distance_extra_add,  // adds the distance extra bits and checks the reach
    copy,                // copies one byte of the current match
    zlib_cmf_check,      // CMF complete: CM and CINFO checked, then FLG is read
    zlib_flg_check,      // FLG complete: FCHECK and FDICT checked, then the first block header
    zlib_adler_check,    // the trailer is complete: compared when verification is on
    block_end,           // leaves the block: next header, or the end of the stream
    done,
    refused,
};

inline constexpr std::size_t k_inflate_window_size = k_deflate_window_size;
inline constexpr std::size_t k_inflate_lengths_max =
    k_deflate_literal_length_symbols + k_deflate_distance_symbols;

// Work the tables of one dynamic block may write (D-WP1-0061): the lengths (at most all of them),
// the 19 code length code lengths, and for each of the three tables its counts (16) and its
// symbols.
inline constexpr std::uint64_t k_inflate_table_work_max =
    k_inflate_lengths_max + k_deflate_code_length_symbols +
    (k_deflate_literal_length_symbols + 16) + (k_deflate_distance_symbols + 16) +
    (k_deflate_code_length_symbols + 16);
static_assert(k_inflate_table_work_max <= 8192);

struct inflate_state {
    std::array<std::uint8_t, k_inflate_window_size> window{};
    std::uint32_t ring_position = 0; // next window slot to write
    std::uint32_t history = 0;       // bytes produced, saturated at the window size
    bit_reader bits{};
    inflate_phase phase = inflate_phase::read_field;
    inflate_refusal refusal = inflate_refusal::none;

    std::uint32_t field_value = 0;
    std::uint32_t field_have = 0;
    std::uint32_t field_need = 3;
    inflate_phase field_next = inflate_phase::block_header;

    bool last_block = false;
    bool fixed_block = false;
    std::uint32_t stored_remaining = 0;
    std::uint32_t copy_remaining = 0;
    std::uint16_t length_symbol = 0; // the length code of the match in progress (D-WP1-0069)
    std::uint32_t copy_distance = 0;
    std::uint8_t pending_literal = 0;
    huffman_cursor cursor{};

    huffman_table literal_table{};
    huffman_table distance_table{};
    huffman_table codelength_table{};
    std::array<std::uint8_t, k_inflate_lengths_max> lengths{};
    std::array<std::uint8_t, k_deflate_code_length_symbols> codelength_lengths{};
    std::uint32_t hlit = 0;
    std::uint32_t hdist = 0;
    std::uint32_t hclen = 0;
    std::uint32_t lengths_index = 0;
    std::uint32_t codelength_index = 0;
    std::uint8_t repeat_symbol = 0;

    std::uint64_t work_units = 0; // output bytes and table positions written (D-WP1-0061)

    bool zlib_wrapped = false;  // RFC 1950 envelope around the deflate stream
    bool verify_adler = false;  // compare the trailer (the caller's verify_checksums)
    bool adler_checked = false; // the trailer was compared and matched
    std::uint32_t zlib_cmf = 0; // CMF of the envelope, kept for the FCHECK of FLG
    adler32_sums adler{};       // Adler-32 of every output byte
};

// Size and alignment of the state (IMG-INFLATE, section 2.1, criterion (h)). The ceiling is the one
// the leader fixed for the PNG consumer: it is not raised by an agent (ajuste-284 §3). The two
// constants are exported for IMG-PNG, which sizes its own state from them.
inline constexpr std::size_t k_inflate_state_ceiling = 40960;
static_assert(sizeof(inflate_state) <= k_inflate_state_ceiling);
static_assert(std::is_trivially_destructible_v<inflate_state>);
static_assert(std::is_nothrow_default_constructible_v<inflate_state>);
inline constexpr std::size_t k_inflate_state_size = sizeof(inflate_state);
inline constexpr std::size_t k_inflate_state_align = alignof(inflate_state);

// The work of a call so far: bytes taken from the source plus the units of work_units.
[[nodiscard]] inline std::uint64_t inflate_work(const inflate_state &state) noexcept {
    return state.bits.bytes_taken + state.work_units;
}

struct inflate_result {
    inflate_status status;
    std::size_t written;
};

// Moves to the refused phase; sticky, every later call returns the same refusal.
inline void refuse(inflate_state &state, inflate_refusal reason) noexcept {
    state.refusal = reason;
    state.phase = inflate_phase::refused;
}

} // namespace glintfx::compression::detail
