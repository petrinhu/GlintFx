// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "compression/inflate_state.hpp"

// inflate_begin.hpp - the start of one stream: raw deflate (RFC 1951) or the zlib envelope (RFC
// 1950), and whether the Adler-32 trailer is compared. The state is reset in full, so a reused
// state never keeps the window or the tables of the stream before.

namespace glintfx::compression::detail {

void inflate_begin(inflate_state &state, bool zlib_wrapped, bool verify_adler) noexcept;

} // namespace glintfx::compression::detail
