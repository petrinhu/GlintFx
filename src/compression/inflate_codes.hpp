// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "compression/inflate_state.hpp"
#include "compression/output_sink.hpp"

// inflate_codes.hpp - the symbols of a compressed block (RFC 1951 section 3.2.5): a literal, the
// end of block, or a length that a distance follows. Each dispatch is a transition; the bit reading
// that produced the symbol is in the machine.

namespace glintfx::compression::detail {

// Phase literal_symbol: a literal goes to literal_emit, 256 ends the block, 257..285 start a
// length, and 286 and 287 are refused.
void dispatch_literal_symbol(inflate_state &state, std::uint16_t symbol) noexcept;

// Phase length_extra_add: adds the extra bits to the length and goes to the distance.
void finish_length_extra(inflate_state &state) noexcept;

// Phase distance_symbol: symbols 30 and 31 are refused; others start the distance's extra bits.
void dispatch_distance_symbol(inflate_state &state, std::uint16_t symbol) noexcept;

// Phase distance_extra_add: adds the extra bits, and refuses a reach beyond the bytes produced so
// far.
void finish_distance_extra(inflate_state &state) noexcept;

// Phase copy, one byte: precondition copy_remaining > 0 and !sink.full().
void copy_one_byte(inflate_state &state, output_sink &sink) noexcept;

} // namespace glintfx::compression::detail
