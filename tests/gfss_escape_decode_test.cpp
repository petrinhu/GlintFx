// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <iterator>
#include <print>
#include <string>
#include <string_view>

#include "gfss/escape_decode.hpp"
#include "gfss_tokens_as_vector.hpp"
#include <glintfx/gfss/tokenizer.hpp>
using glintfx::style::test_support::gfss_tokens_as_vector;

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_escape_decode_test.cpp - GFSS-IDENT-ESCAPE-DECODE (D-WP1-0122,
// D-WP1-0121, GODS_LAWS.md GL-20/GL-40): the decoder's own table. The
// oracle is CSS Syntax 3 (4.3.5, 4.3.7, 4.3.8, https://www.w3.org/TR/
// css-syntax-3/), written by hand here, never copied from the decoder's
// output. Every row names the paragraph it proves. The test counts its
// rows and prints them, and zero rows fails the run (GL-40).

namespace {

using glintfx::style::detail::decode_css_escapes;
using glintfx::style::detail::escape_end;
using glintfx::style::detail::escape_mode;

struct decode_row {
    std::string_view raw;
    escape_mode mode = escape_mode::identifier;
    std::string expected; // bytes, UTF-8, written by hand from the norma
    std::string_view paragraph;
};

// Byte-exact expectations. A "\x" followed by a hex digit would greedily
// read that digit as part of the escape, so every such byte is split
// with a string-literal break: "\x04" "1" is two bytes, not one.
const decode_row k_rows[] = {
    {"a\\:b", escape_mode::identifier, "a:b", "4.3.7 common character"},
    {"\\31 23", escape_mode::identifier, "123", "4.3.7 hex, one space consumed"},
    {"\\31\r\n23", escape_mode::identifier, "123", "D-WP1-0121: CR LF after hex is one break"},
    {"\\41\tB", escape_mode::identifier, "AB", "4.3.7 hex, tab consumed"},
    {"\\0041", escape_mode::identifier, "A", "4.3.7 up to six digits: 0041 is 0x41"},
    {"\\000041", escape_mode::identifier, "A", "4.3.7 six digits: 000041 is 0x41"},
    {"\\000041 b", escape_mode::identifier, "Ab",
     "4.3.7 six digits then the optional space is consumed, b stays"},
    {"\\0000041", escape_mode::identifier,
     "\x04"
     "1",
     "4.3.7 six digits stop: 000004 then literal 1"},
    {"\\0", escape_mode::identifier, "\xEF\xBF\xBD", "4.3.7 zero is U+FFFD (3 bytes, raw is 2)"},
    {"\\D800", escape_mode::identifier, "\xEF\xBF\xBD", "4.3.7 surrogate is U+FFFD"},
    {"\\110000", escape_mode::identifier, "\xEF\xBF\xBD", "4.3.7 above U+10FFFF is U+FFFD"},
    {"\\10FFFF", escape_mode::identifier, "\xF4\x8F\xBF\xBF", "4.3.7 largest scalar value"},
    {"\\E9", escape_mode::identifier, "\xC3\xA9", "4.3.7 U+00E9 in UTF-8"},
    {"\\61b", escape_mode::identifier, "\xD8\x9B", "4.3.7 61b is one hex run: U+061B"},
    {"\\61 b", escape_mode::identifier, "ab", "4.3.7: the space ends the hex run, b stays"},
    {"\\\xC3\xA9", escape_mode::identifier, "\xC3\xA9", "4.3.8 non-hex: whole code point copied"},
    {"\\31", escape_mode::identifier, "1", "4.3.7 hex at the very end of the text"},
    {"\\", escape_mode::identifier, "\xEF\xBF\xBD", "4.3.7 EOF branch in an identifier"},
    {"abc-1", escape_mode::identifier, "abc-1", "no escape: byte-for-byte copy"},
    {"a\\\na", escape_mode::string, "aa", "4.3.5 continuation LF is removed"},
    {"a\\\r\nb", escape_mode::string, "ab", "4.3.5 continuation CR LF is removed as one"},
    {"a\\\fb", escape_mode::string, "ab", "4.3.5 continuation FF is removed"},
    {"a\\", escape_mode::string, "a", "4.3.5 EOF after backslash in a string: nothing"},
    {"v\\61l", escape_mode::string, "val", "4.3.5 hex escape inside a string"},
    {"a\\\"b", escape_mode::string, "a\"b", "4.3.5 escaped quote inside a string"},
    {"\\\n", escape_mode::identifier, "\\\n",
     "4.3.8 backslash+newline is not an escape in an ident"},
};

} // namespace

GLINTFX_TEST(gltfx_gfss_escape_decode_table_matches_the_css_syntax_norm) {
    std::size_t counted = 0;
    for (const decode_row &row : k_rows) {
        const std::string got = decode_css_escapes(row.raw, row.mode);
        std::println("escape_decode row {}: {} ({})", counted, row.paragraph,
                     got == row.expected ? "ok" : "DIFF");
        GLINTFX_CHECK(got == row.expected);
        ++counted;
    }
    GLINTFX_CHECK(counted > 0);
    std::println("escape_decode_table_rows={}", counted);
}

// The boundary the decoder consumes must be the boundary the tokenizer
// already cut (D-WP1-0121). Each row goes through the real tokenizer:
// the identifier's lexeme is the whole input, and escape_end walks it
// to exactly lexeme.size() with CR LF after hex as one whitespace.
GLINTFX_TEST(gltfx_gfss_escape_end_consumes_exactly_the_tokenizer_lexeme) {
    const std::string_view source = "a\\31\r\n23";
    const auto tokens = gfss_tokens_as_vector(source);
    GLINTFX_CHECK(!tokens.empty());
    if (tokens.empty()) {
        return;
    }
    const std::string_view lexeme = tokens.front().lexeme;
    GLINTFX_CHECK(lexeme == source);
    // The escape starts at byte 1 of the lexeme; its end must be byte 6,
    // so the two bytes "23" that follow are plain literal text.
    GLINTFX_CHECK_EQ(escape_end(lexeme, 1, escape_mode::identifier), static_cast<std::size_t>(6));
    GLINTFX_CHECK(lexeme.substr(6) == "23");
}

GLINTFX_TEST(gltfx_gfss_escape_end_takes_cr_lf_after_hex_as_one_break) {
    const std::string_view lone = "\\31\r\n";
    GLINTFX_CHECK_EQ(escape_end(lone, 0, escape_mode::identifier), static_cast<std::size_t>(5));
    const std::string_view lf_only = "\\31\n";
    GLINTFX_CHECK_EQ(escape_end(lf_only, 0, escape_mode::identifier), static_cast<std::size_t>(4));
}

// Differential check: for each escape spelling, the tokenizer's own lexeme
// for "a<escape>z" must end where escape_end says the escape ends, so the
// decoder and the lexer never disagree about where an escape stops. The
// trailing "z" is a plain letter, never hex, so it is the first byte after.
GLINTFX_TEST(gltfx_gfss_escape_end_agrees_with_the_tokenizer_on_every_spelling) {
    const char *const spellings[] = {"\\31 ", "\\31\r\n", "\\31\n",     "\\61b",  "\\000041 ",
                                     "\\0",   "\\E9",     "\\\xC3\xA9", "\\31\t", "\\110000"};
    std::size_t counted = 0;
    for (const char *spelling : spellings) {
        const std::string source = std::string("a") + spelling + "z";
        const auto tokens = gfss_tokens_as_vector(source);
        GLINTFX_CHECK(!tokens.empty());
        if (tokens.empty()) {
            continue;
        }
        GLINTFX_CHECK(tokens.front().lexeme.size() == source.size());
        GLINTFX_CHECK_EQ(escape_end(source, 1, escape_mode::identifier), source.size() - 1);
        ++counted;
    }
    GLINTFX_CHECK_EQ(counted, static_cast<std::size_t>(std::size(spellings)));
    std::println("escape_end_tokenizer_spellings={}", counted);
}
