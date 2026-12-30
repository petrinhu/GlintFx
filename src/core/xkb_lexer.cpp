// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/xkb_lexer.hpp"

#include <string_view>

// core/xkb_lexer.cpp - KEYMAP-LEX-TOKENS (GL-06). One helper per token family; next() only chooses
// which.

namespace glintfx::xkb {

namespace {

constexpr std::string_view k_punctuation = "{}[]();,=+-*/:.!~|&^";

constexpr bool is_blank(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v' || c == '\n';
}
constexpr bool is_digit(char c) noexcept { return c >= '0' && c <= '9'; }
constexpr bool is_identifier_start(char c) noexcept {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
constexpr bool is_identifier_char(char c) noexcept { return is_identifier_start(c) || is_digit(c); }
constexpr bool is_hex_digit(char c) noexcept {
    return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
constexpr bool is_keycode_name_char(char c) noexcept { return c > ' ' && c <= '~' && c != '>'; }
constexpr std::string_view without_final_nul(std::string_view text) noexcept {
    if (text.ends_with('\0')) {
        text.remove_suffix(1);
    }
    return text;
}
constexpr bool is_punctuation(char c) noexcept {
    return k_punctuation.find(c) != std::string_view::npos;
}

} // namespace

lexer::lexer(std::string_view source) noexcept : source_(without_final_nul(source)) {}

char lexer::peek(std::size_t ahead) const noexcept {
    const std::size_t at = pos_ + ahead;
    return at < source_.size() ? source_[at] : '\0';
}

void lexer::bump() noexcept {
    if (pos_ >= source_.size()) {
        return;
    }
    if (source_[pos_] == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }
    ++pos_;
}

void lexer::skip_line_comment() noexcept {
    while (pos_ < source_.size() && peek() != '\n') {
        bump();
    }
}

std::optional<lex_error> lexer::skip_block_comment() noexcept {
    const std::uint32_t line = line_;
    const std::uint32_t column = column_;
    bump(); // '/'
    bump(); // '*'
    while (!(peek() == '*' && peek(1) == '/')) {
        if (pos_ >= source_.size()) {
            return lex_error{lex_error_kind::unterminated_comment, line, column};
        }
        bump();
    }
    bump(); // '*'
    bump(); // '/'
    return std::nullopt;
}

std::optional<lex_error> lexer::skip_blank_and_comments() noexcept {
    while (pos_ < source_.size()) {
        const char c = peek();
        if (is_blank(c)) {
            bump();
        } else if (c == '#' || (c == '/' && peek(1) == '/')) {
            skip_line_comment();
        } else if (c == '/' && peek(1) == '*') {
            if (auto unterminated = skip_block_comment()) {
                return unterminated;
            }
        } else {
            break;
        }
    }
    return std::nullopt;
}

std::expected<token, lex_error> lexer::lex_identifier() noexcept {
    const std::size_t start = pos_;
    token out{token_kind::identifier, {}, '\0', line_, column_};
    while (is_identifier_char(peek())) {
        bump();
    }
    out.text = source_.substr(start, pos_ - start);
    return out;
}

std::expected<token, lex_error> lexer::lex_number() noexcept {
    const std::size_t start = pos_;
    const std::uint32_t line = line_;
    const std::uint32_t column = column_;
    const lex_error malformed{lex_error_kind::malformed_number, line, column};
    if (peek() == '0' && (peek(1) == 'x' || peek(1) == 'X')) {
        bump();
        bump();
        if (!is_hex_digit(peek())) {
            return std::unexpected(malformed);
        }
        while (is_hex_digit(peek())) {
            bump();
        }
    } else {
        while (is_digit(peek())) {
            bump();
        }
    }
    if (is_identifier_char(peek())) {
        return std::unexpected(malformed);
    }
    return token{token_kind::number, source_.substr(start, pos_ - start), '\0', line, column};
}

// Steps over a backslash and the byte it protects, so an escaped quote does not close the string.
// A line break is never protected: it stays for lex_string to report.
void lexer::skip_escape() noexcept {
    bump(); // '\\'
    if (peek() != '\n') {
        bump();
    }
}

std::expected<token, lex_error> lexer::lex_string() noexcept {
    const std::uint32_t line = line_;
    const std::uint32_t column = column_;
    const lex_error open_error_unterminated{lex_error_kind::unterminated_string, line, column};
    bump(); // opening quote
    const std::size_t body_start = pos_;
    while (true) {
        if (pos_ >= source_.size()) {
            return std::unexpected(open_error_unterminated);
        }
        const char c = peek();
        if (c == '\n') {
            return std::unexpected(lex_error{lex_error_kind::string_line_break, line, column});
        }
        if (c == '"') {
            break;
        }
        if (c == '\\') {
            skip_escape();
        } else {
            bump();
        }
    }
    token out{token_kind::string, source_.substr(body_start, pos_ - body_start), '\0', line,
              column};
    bump(); // closing quote
    return out;
}

std::expected<token, lex_error> lexer::lex_keycode_name() noexcept {
    const std::uint32_t line = line_;
    const std::uint32_t column = column_;
    bump(); // '<'
    const std::size_t name_start = pos_;
    while (true) {
        if (pos_ >= source_.size()) {
            return std::unexpected(
                lex_error{lex_error_kind::unterminated_keycode_name, line, column});
        }
        const char c = peek();
        if (c == '>') {
            break;
        }
        if (!is_keycode_name_char(c)) {
            return std::unexpected(
                lex_error{lex_error_kind::invalid_keycode_name_character, line_, column_});
        }
        bump();
    }
    token out{token_kind::keycode_name, source_.substr(name_start, pos_ - name_start), '\0', line,
              column};
    bump(); // '>'
    return out;
}

std::expected<token, lex_error> lexer::next() noexcept {
    if (sticky_error_) {
        return std::unexpected(*sticky_error_);
    }
    if (auto skipped = skip_blank_and_comments()) {
        sticky_error_ = skipped;
        return std::unexpected(*skipped);
    }
    if (pos_ >= source_.size()) {
        return token{token_kind::end_of_input, {}, '\0', line_, column_};
    }

    const char c = peek();
    std::expected<token, lex_error> result;
    if (is_identifier_start(c)) {
        result = lex_identifier();
    } else if (is_digit(c)) {
        result = lex_number();
    } else if (c == '"') {
        result = lex_string();
    } else if (c == '<') {
        result = lex_keycode_name();
    } else if (is_punctuation(c)) {
        const token out{token_kind::punctuation, source_.substr(pos_, 1), c, line_, column_};
        bump();
        result = out;
    } else {
        result = std::unexpected(lex_error{lex_error_kind::invalid_character, line_, column_});
    }

    if (!result) {
        sticky_error_ = result.error();
    }
    return result;
}

} // namespace glintfx::xkb
