// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// core/diag/id.hpp - the identifiers of the glintfx diagnostics. GENERATED from the diagnostic
// registry: do not edit by hand.
//
// One identifier names one CAUSE of a refusal, not one place in the code. The value of an
// enumerator is its public number: GF3012 is 3012, and 0 is unknown.
//
// APPEND-ONLY CONTRACT: once published, a number and its name never change and are never given
// another meaning. A retired identifier stays here. Compare the identifier, never the text that
// core/diag/lookup.hpp returns for it: the message, the help and the URL may be reworded.

namespace glintfx {

// NOLINTNEXTLINE(performance-enum-size) reason: 32 bits, the width of gltfx_err_code, is ABI
enum class gltfx_diag_id : std::uint32_t {
    unknown = 0,
    // GF1003
    asset_file_missing = 1003,
    // GF3012
    gfss_color_bad_hex = 3012,
};

} // namespace glintfx
