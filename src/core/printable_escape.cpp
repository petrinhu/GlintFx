// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "core/printable_escape.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace glintfx::core {
namespace {

constexpr char k_hex[] = "0123456789abcdef";

// One unit of the output: an escape (2 or 4 bytes), or one character that passes as it is (1 to 4
// bytes). `consumed` is how many input bytes the unit covers; `length` how many output bytes.
struct unit {
    std::size_t consumed = 0;
    std::size_t length = 0;
    std::array<char, 4> text{};
};

// \xHH for one byte: the lead byte of a character that is written out is escaped alone, and the
// continuation bytes that follow it are then stray bytes, each escaped alone too.
unit hex_unit(unsigned char byte) noexcept {
    unit u;
    u.consumed = 1;
    u.length = 4;
    u.text = {'\\', 'x', k_hex[byte >> 4], k_hex[byte & 0x0F]};
    return u;
}

unit named_unit(char letter) noexcept {
    unit u;
    u.consumed = 1;
    u.length = 2;
    u.text = {'\\', letter, '\0', '\0'};
    return u;
}

// Length of the well-formed UTF-8 sequence that starts at text[pos] (Table 3-7 of the Unicode
// standard), or 0 when the lead byte does not open one. Second-byte ranges are narrowed for E0,
// ED, F0 and F4, which exclude overlong forms, surrogates and values above U+10FFFF.
std::size_t sequence_length(std::string_view text, std::size_t pos) noexcept {
    const auto lead = static_cast<unsigned char>(text[pos]);
    std::size_t need = 0;
    unsigned char second_lo = 0x80;
    unsigned char second_hi = 0xBF;
    if (lead >= 0xC2 && lead <= 0xDF) {
        need = 2;
    } else if (lead >= 0xE0 && lead <= 0xEF) {
        need = 3;
    } else if (lead >= 0xF0 && lead <= 0xF4) {
        need = 4;
    } else {
        return 0;
    }
    if (lead == 0xE0) {
        second_lo = 0xA0;
    } else if (lead == 0xED) {
        second_hi = 0x9F;
    } else if (lead == 0xF0) {
        second_lo = 0x90;
    } else if (lead == 0xF4) {
        second_hi = 0x8F;
    }
    if (text.size() - pos < need) {
        return 0;
    }
    for (std::size_t k = 1; k < need; ++k) {
        const auto byte = static_cast<unsigned char>(text[pos + k]);
        const unsigned char lo = k == 1 ? second_lo : 0x80;
        const unsigned char hi = k == 1 ? second_hi : 0xBF;
        if (byte < lo || byte > hi) {
            return 0;
        }
    }
    return need;
}

std::uint32_t code_point(std::string_view text, std::size_t pos, std::size_t length) noexcept {
    const auto lead = static_cast<unsigned char>(text[pos]);
    std::uint32_t cp = 0;
    if (length == 2) {
        cp = lead & 0x1Fu;
    } else if (length == 3) {
        cp = lead & 0x0Fu;
    } else {
        cp = lead & 0x07u;
    }
    for (std::size_t k = 1; k < length; ++k) {
        cp = (cp << 6) | (static_cast<unsigned char>(text[pos + k]) & 0x3Fu);
    }
    return cp;
}

// The well-formed characters that are written out anyway: the code points listed in
// printable_escape.hpp.
bool is_written_out(std::uint32_t cp) noexcept {
    return (cp >= 0x80 && cp <= 0x9F) || cp == 0x061C || cp == 0x200E || cp == 0x200F ||
           (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2066 && cp <= 0x2069) || cp == 0x2028 ||
           cp == 0x2029;
}

bool is_lower_hex(char c) noexcept { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }

// A backslash that opens an escape already written out: \n, \r, \t, or \xHH with lowercase hex
// (the form the error path uses, see gltfx_err::with_path). The whole token passes as one unit, so
// a cut never splits it. Any other backslash is one character, as before.
unit written_escape_unit(std::string_view text, std::size_t pos) noexcept {
    unit u;
    u.consumed = 1;
    u.length = 1;
    u.text[0] = '\\';
    if (pos + 1 >= text.size()) {
        return u;
    }
    const char next = text[pos + 1];
    std::size_t width = 0;
    if (next == 'n' || next == 'r' || next == 't') {
        width = 2;
    } else if (next == 'x' && pos + 3 < text.size() && is_lower_hex(text[pos + 2]) &&
               is_lower_hex(text[pos + 3])) {
        width = 4;
    }
    if (width == 0) {
        return u;
    }
    u.consumed = width;
    u.length = width;
    for (std::size_t k = 0; k < width; ++k) {
        u.text[k] = text[pos + k];
    }
    return u;
}

unit describe(std::string_view text, std::size_t pos) noexcept {
    const auto byte = static_cast<unsigned char>(text[pos]);
    if (byte == '\\') {
        return written_escape_unit(text, pos);
    }
    if (byte >= 0x20 && byte < 0x7F) {
        unit u;
        u.consumed = 1;
        u.length = 1;
        u.text[0] = text[pos];
        return u;
    }
    switch (byte) {
    case '\n':
        return named_unit('n');
    case '\r':
        return named_unit('r');
    case '\t':
        return named_unit('t');
    default:
        break;
    }
    if (byte < 0x80) {
        return hex_unit(byte);
    }
    const std::size_t length = sequence_length(text, pos);
    if (length == 0 || is_written_out(code_point(text, pos, length))) {
        return hex_unit(byte);
    }
    unit u;
    u.consumed = length;
    u.length = length;
    for (std::size_t k = 0; k < length; ++k) {
        u.text[k] = text[pos + k];
    }
    return u;
}

} // namespace

printable_escape_result printable_escape(std::string_view text, std::span<char> out) noexcept {
    std::size_t pos = 0;
    std::size_t written = 0;
    while (pos < text.size()) {
        const unit u = describe(text, pos);
        if (out.size() - written < u.length) {
            break;
        }
        for (std::size_t k = 0; k < u.length; ++k) {
            out[written + k] = u.text[k];
        }
        written += u.length;
        pos += u.consumed;
    }
    return {written, pos == text.size()};
}

} // namespace glintfx::core
