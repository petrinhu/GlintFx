// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "compression/inflate_state.hpp"

// inflate_dynamic_header.hpp - the header of a dynamic block (RFC 1951 section 3.2.7): the counts,
// the code length code lengths, and the run of literal and distance lengths they describe.

namespace glintfx::compression::detail {

// Phase dynamic_counts: HLIT (at most 286), HDIST (at most 30), HCLEN, from the 14-bit field.
void split_dynamic_counts(inflate_state &state) noexcept;

// Phase codelength_store: keeps one code length code length, then reads the next or builds its
// table.
void store_codelength(inflate_state &state) noexcept;

// Phase codelength_symbol: applies one decoded code length symbol (0 to 15 is a length; 16, 17, 18
// start a repeat whose extra bits are the next field).
void apply_codelength_symbol(inflate_state &state, std::uint16_t symbol) noexcept;

// Phase repeat_apply: copies the previous length (16) or writes zeros (17, 18) as the field says.
void apply_repeat(inflate_state &state) noexcept;

} // namespace glintfx::compression::detail
