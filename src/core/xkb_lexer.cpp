// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/xkb_lexer.hpp"

// core/xkb_lexer.cpp - KEYMAP-LEX-TOKENS (GL-06). Stub: an empty stream, so the test is seen red.

namespace glintfx::xkb {

lexer::lexer(std::string_view source) noexcept : source_(source) {}

std::expected<token, lex_error> lexer::next() noexcept {
    return token{token_kind::end_of_input, source_.substr(0, 0), '\0', line_, column_};
}

} // namespace glintfx::xkb
