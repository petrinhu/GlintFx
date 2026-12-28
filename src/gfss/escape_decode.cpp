// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "escape_decode.hpp"

#include "code_point.hpp"

// escape_decode.cpp - GFSS-IDENT-ESCAPE-DECODE (D-WP1-0122, CSS Syntax 3
// 4.3.5, 4.3.7 and 4.3.8). One boundary function and one decoder, both
// of them small enough to read top to bottom.

namespace glintfx::style::detail {

namespace {

constexpr char32_t k_replacement_character = 0xFFFD;
constexpr std::size_t k_max_hex_digits = 6;

// Bytes taken by the UTF-8 sequence starting at text[pos], clamped to
// the end of the text. A lead byte that promises more bytes than remain
// is counted short, never past the end.
[[nodiscard]] std::size_t utf8_sequence_length(std::string_view text, std::size_t pos) noexcept {
    const auto lead = static_cast<unsigned char>(text[pos]);
    std::size_t length = 1;
    if ((lead & 0xE0U) == 0xC0U) {
        length = 2;
    } else if ((lead & 0xF0U) == 0xE0U) {
        length = 3;
    } else if ((lead & 0xF8U) == 0xF0U) {
        length = 4;
    }
    const std::size_t remaining = text.size() - pos;
    return length < remaining ? length : remaining;
}

// Bytes of the whitespace starting at text[pos]: 2 for CR LF (one break,
// D-WP1-0121), 1 for any other whitespace, 0 when there is none.
[[nodiscard]] std::size_t whitespace_width(std::string_view text, std::size_t pos) noexcept {
    if (pos >= text.size() || !is_whitespace(static_cast<unsigned char>(text[pos]))) {
        return 0;
    }
    const bool is_crlf = is_carriage_return(static_cast<unsigned char>(text[pos])) &&
                         pos + 1 < text.size() && text[pos + 1] == '\n';
    return is_crlf ? 2 : 1;
}

// Index one past up to six hex digits, starting at `pos`.
[[nodiscard]] std::size_t hex_run_end(std::string_view text, std::size_t pos) noexcept {
    std::size_t end = pos;
    while (end < text.size() && end - pos < k_max_hex_digits &&
           is_hex_digit(static_cast<unsigned char>(text[end]))) {
        ++end;
    }
    return end;
}

// Width of the newline at text[pos] when it is a line break of its own
// kind (LF, CR, FF, or CR LF as one), 0 otherwise.
[[nodiscard]] std::size_t newline_width(std::string_view text, std::size_t pos) noexcept {
    if (pos >= text.size() || !is_newline(static_cast<unsigned char>(text[pos]))) {
        return 0;
    }
    return whitespace_width(text, pos);
}

// Value of the hex digits in text[begin, end), with no overflow: six
// digits never exceed 0xFFFFFF.
[[nodiscard]] char32_t hex_value_of(std::string_view text, std::size_t begin,
                                    std::size_t end) noexcept {
    char32_t value = 0;
    for (std::size_t i = begin; i < end; ++i) {
        const auto digit = static_cast<unsigned char>(text[i]);
        const char32_t nibble = is_digit(digit)  ? digit - '0'
                                : (digit >= 'a') ? digit - 'a' + 10
                                                 : digit - 'A' + 10;
        value = value * 16 + nibble;
    }
    return value;
}

// 4.3.7's own substitution: zero, a surrogate, and anything past U+10FFFF
// all become U+FFFD. The rule looks at the value, never at the raw width.
[[nodiscard]] char32_t sanitize_code_point(char32_t value) noexcept {
    const bool surrogate = value >= 0xD800 && value <= 0xDFFF;
    if (value == 0 || surrogate || value > 0x10FFFF) {
        return k_replacement_character;
    }
    return value;
}

// Appends the UTF-8 bytes of one code point. The sanitized value is
// always a valid scalar value, so the four branches cover every case.
void append_utf8(std::string &out, char32_t cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

// The hex branch: decodes the digits and drops the one optional
// whitespace that ends them, so `escape_end` and this agree on the bytes.
void append_hex_escape(std::string_view text, std::size_t backslash, std::string &out) {
    const std::size_t digits_end = hex_run_end(text, backslash + 1);
    append_utf8(out, sanitize_code_point(hex_value_of(text, backslash + 1, digits_end)));
}

} // namespace

std::size_t escape_end(std::string_view text, std::size_t backslash, escape_mode mode) noexcept {
    const std::size_t first = backslash + 1;
    if (first >= text.size()) {
        return text.size(); // EOF right after the backslash: nothing more to consume.
    }
    const auto next = static_cast<unsigned char>(text[first]);
    if (is_newline(next)) {
        return mode == escape_mode::string ? first + newline_width(text, first) : first;
    }
    if (is_hex_digit(next)) {
        const std::size_t digits_end = hex_run_end(text, first);
        return digits_end + whitespace_width(text, digits_end);
    }
    return first + utf8_sequence_length(text, first);
}

std::string decode_css_escapes(std::string_view raw, escape_mode mode) {
    // No reserve(): a capacity taken from the raw size would be sized by input
    // length (critério 2 do GL-12); push_back grows the string as it needs.
    std::string out;
    std::size_t index = 0;
    while (index < raw.size()) {
        if (raw[index] != '\\') {
            out.push_back(raw[index]);
            ++index;
            continue;
        }
        const std::size_t end = escape_end(raw, index, mode);
        const std::size_t first = index + 1;
        if (first >= raw.size()) {
            if (mode == escape_mode::identifier) {
                append_utf8(out, k_replacement_character);
            }
        } else if (is_newline(static_cast<unsigned char>(raw[first]))) {
            if (mode == escape_mode::identifier) {
                out.push_back('\\');
            }
        } else if (is_hex_digit(static_cast<unsigned char>(raw[first]))) {
            append_hex_escape(raw, index, out);
        } else {
            out.append(raw.substr(first, end - first));
        }
        index = end;
    }
    return out;
}

} // namespace glintfx::style::detail
