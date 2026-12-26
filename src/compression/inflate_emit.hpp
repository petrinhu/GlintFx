// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "compression/inflate_state.hpp"
#include "compression/output_sink.hpp"

// inflate_emit.hpp - the one way a byte leaves the inflate: it goes to the caller's span and into
// the window, so later copies can reach it (RFC 1951 section 2: distances reach back 32,768 bytes).

namespace glintfx::compression::detail {

// Precondition: !sink.full(). Writes `value` to the window and to the sink, and counts the work.
void emit_byte(inflate_state &state, output_sink &sink, std::uint8_t value) noexcept;

} // namespace glintfx::compression::detail
