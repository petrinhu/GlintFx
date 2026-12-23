// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include <glintfx/gfss/token.hpp>
#include <glintfx/gfss/tokenizer.hpp>

// tokenize_unbounded.hpp - internal, never installed. The parsers that
// already run on a whole, already-read sheet or selector text
// (sheet_parse.cpp, selector_parse.cpp) keep their infallible shape: they
// have no error channel for a ceiling, and the sheet-level ceiling belongs
// to GFSS-FOLHA-CUSTO-E-TETOS, not to this line. The public
// gltfx_gfss_tokenize() enforces GFSS-TOKENIZE-TETO; this loop is the same
// scan without that check, reached only from inside the library.

namespace glintfx::style::detail {

[[nodiscard]] inline std::vector<gltfx_gfss_token> tokenize_unbounded(std::string_view source) {
    std::vector<gltfx_gfss_token> tokens;
    gltfx_gfss_cursor cursor{.source = source};
    gltfx_gfss_token token;
    bool more = true;
    while (more) {
        more = gltfx_gfss_next_token(cursor, token);
        tokens.push_back(token);
    }
    return tokens;
}

} // namespace glintfx::style::detail
