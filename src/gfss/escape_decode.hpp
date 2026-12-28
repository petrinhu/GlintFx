// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace glintfx::style::detail {

// Which production the text belongs to, because the two differ in one
// case: a backslash followed by a newline. In a quoted string it is a
// line continuation and both vanish (CSS Syntax 3, 4.3.5). In an
// identifier it is not an escape at all (4.3.8), so the backslash
// stays as a literal byte. The tokenizer never hands an identifier
// that shape, so that branch is a defined answer, not a reachable one.
enum class escape_mode : unsigned char {
    identifier,
    string,
};

// Index one past the escape whose backslash sits at text[backslash].
// This is the only place that decides where an escape ends: it mirrors
// consume_escaped_code_point() (lexical_rules.cpp) and
// consume_string_escape() (tokenizer.cpp), so the decoder consumes
// exactly the bytes the tokenizer already cut into the lexeme. A CR LF
// after the hex digits is one whitespace (D-WP1-0121). Never allocates.
[[nodiscard]] std::size_t escape_end(std::string_view text, std::size_t backslash,
                                     escape_mode mode) noexcept;

// Resolves every escape in `raw` and returns the decoded text as an
// owned copy. Decoding happens once, here; the caller compares the
// result and never reads the raw bytes again as a selector (D-WP1-0122).
// Not noexcept: the result is a std::string, and building it allocates.
[[nodiscard]] std::string decode_css_escapes(std::string_view raw, escape_mode mode);

} // namespace glintfx::style::detail
