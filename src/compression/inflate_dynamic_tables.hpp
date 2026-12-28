// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "compression/inflate_state.hpp"

// inflate_dynamic_tables.hpp - building the tables of a dynamic block from its lengths (RFC 1951
// section 3.2.7). Which fits are acceptable is decided here, in one place: a literal table must
// hold the end of block (256), and only the empty or the one-bit distance set may be incomplete
// (the zlib rule).

namespace glintfx::compression::detail {

// Builds the code length code table (complete, or refused).
void build_codelength_table(inflate_state &state) noexcept;

// Phase tables_build: builds the literal and distance tables from the lengths, and checks their
// fits.
void build_dynamic_tables(inflate_state &state) noexcept;

} // namespace glintfx::compression::detail
