// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include "compression/inflate_state.hpp"

// zlib_envelope.hpp - the RFC 1950 wrapper around a deflate stream (IMG-INFLATE, section 2.2): the
// two header bytes CMF and FLG, and the four-byte Adler-32 trailer. Each check is one transition,
// and each refusal names its rule (D-W8-1876).

namespace glintfx::compression::detail {

// Phase zlib_cmf_check: CM must be 8 and CINFO at most 7.
void check_zlib_cmf(inflate_state &state) noexcept;

// Phase zlib_flg_check: CMF * 256 + FLG must be a multiple of 31, and FDICT must be clear.
void check_zlib_flag(inflate_state &state) noexcept;

// Phase zlib_adler_check: the trailer is stored big-endian; it is compared only when verification
// is on.
void check_zlib_adler(inflate_state &state) noexcept;

} // namespace glintfx::compression::detail
