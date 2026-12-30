// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>

// core/xkb_lexer.hpp - KEYMAP-LEX-TOKENS (GL-06): the lexer of the XKB keymap text that the Wayland
// compositor sends by file descriptor. Pure text, no OS call (GL-19 core layer). The parser that
// reads these tokens is a later atom.
//
// Lifetime: token::text is a view into the source given to the lexer; the caller keeps the
// source alive while it reads the tokens.

namespace glintfx::xkb {

enum class token_kind : std::uint8_t {
    identifier,   // a name, e.g. xkb_keymap, Shift, KP_1; text = the name
    keycode_name, // <AE01>; text = the name without the angle brackets
    string,       // "..."; text = the bytes between the quotes as written, escapes not decoded
    number,       // 42 or 0x2A; text = the literal as written
    punctuation,  // one of { } [ ] ( ) ; , = + - * / : . ! ~ | & ^ ; symbol = that character
    end_of_input, // after the last token; text is empty
};

struct token {
    token_kind kind = token_kind::end_of_input;
    std::string_view text{};
    char symbol = '\0';
    std::uint32_t line = 0;   // 1-based
    std::uint32_t column = 0; // 1-based, counted in bytes
};

enum class lex_error_kind : std::uint8_t {
    invalid_character,
    unterminated_string,
    string_line_break,
    unterminated_comment,
    unterminated_keycode_name,
    invalid_keycode_name_character,
    malformed_number,
};

struct lex_error {
    lex_error_kind kind = lex_error_kind::invalid_character;
    // 1-based. For every kind this is the start of the failing construct, except
    // invalid_keycode_name_character, which points at the offending character inside <...>.
    std::uint32_t line = 0;
    std::uint32_t column = 0;
};

class lexer {
  public:
    // One NUL as the very last byte of source ends the input; a NUL anywhere else is a byte like
    // any other, and an error where a token would start.
    explicit lexer(std::string_view source) noexcept;

    // Next token. After end_of_input it keeps returning end_of_input. After an error it keeps
    // returning that same error: the stream is not resumed past a malformed byte.
    [[nodiscard]] std::expected<token, lex_error> next() noexcept;

  private:
    [[nodiscard]] char peek(std::size_t ahead = 0) const noexcept;
    void bump() noexcept;
    [[nodiscard]] std::optional<lex_error> skip_blank_and_comments() noexcept;
    void skip_line_comment() noexcept;
    [[nodiscard]] std::optional<lex_error> skip_block_comment() noexcept;
    void skip_escape() noexcept;
    [[nodiscard]] std::expected<token, lex_error> lex_identifier() noexcept;
    [[nodiscard]] std::expected<token, lex_error> lex_number() noexcept;
    [[nodiscard]] std::expected<token, lex_error> lex_string() noexcept;
    [[nodiscard]] std::expected<token, lex_error> lex_keycode_name() noexcept;

    std::string_view source_;
    std::size_t pos_ = 0;
    std::uint32_t line_ = 1;
    std::uint32_t column_ = 1;
    std::optional<lex_error> sticky_error_;
};

} // namespace glintfx::xkb
