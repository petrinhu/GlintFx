// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <limits>

#include <glintfx/gfss/tokenizer.hpp>

// tokenize_unbounded.hpp - internal, never installed. The parsers that
// already run on a whole, already-read sheet or selector text
// (sheet_parse.cpp, selector_parse.cpp) keep their infallible shape: they
// have no error channel for a ceiling, and the sheet-level ceiling belongs
// to GFSS-FOLHA-CUSTO-E-TETOS, not to this line. This file used to hold a
// second copy of the tokenize loop; it now only names the unbounded
// ceilings, and the scan itself is the public gltfx_gfss_tokenize(), so
// there is one loop, not two.

namespace glintfx::style::detail {

inline constexpr gltfx_gfss_tokenize_options k_unbounded_tokenize_options{
    .max_bytes = std::numeric_limits<std::size_t>::max(),
    .max_tokens = std::numeric_limits<std::size_t>::max(),
};

} // namespace glintfx::style::detail
