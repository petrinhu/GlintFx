// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "compression/inflate_state.hpp"

// inflate_block_header.hpp - the steps around a block: its header (RFC 1951 section 3.2.3), the
// stored block's aligned LEN and NLEN (section 3.2.4), and the end of a block.

namespace glintfx::compression::detail {

// Phase block_header: reads BFINAL and BTYPE from the field. BTYPE 11 is refused.
void decode_block_header(inflate_state &state) noexcept;

// Phase stored_align: drops the bits of the current byte, then reads LEN and NLEN as one 32-bit
// field.
void begin_stored_block(inflate_state &state) noexcept;

// Phase stored_length_check: NLEN must be the one's complement of LEN.
void check_stored_length(inflate_state &state) noexcept;

// Phase block_end: the final block ends the stream (raw mode); any other reads the next header.
void finish_block(inflate_state &state) noexcept;

} // namespace glintfx::compression::detail
