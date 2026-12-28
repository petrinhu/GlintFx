// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/inflate_begin.hpp"

#include "compression/inflate_field.hpp"

// inflate_begin.cpp - the first field of a stream: CMF of two bytes' worth of checks for zlib,
// BFINAL and BTYPE for raw deflate.

namespace glintfx::compression::detail {

void inflate_begin(inflate_state &state, bool zlib_wrapped, bool verify_adler) noexcept {
    state = inflate_state{};
    state.zlib_wrapped = zlib_wrapped;
    state.verify_adler = verify_adler;
    if (zlib_wrapped) {
        start_field(state, 8, inflate_phase::zlib_cmf_check);
    } else {
        start_field(state, 3, inflate_phase::block_header);
    }
}

} // namespace glintfx::compression::detail
