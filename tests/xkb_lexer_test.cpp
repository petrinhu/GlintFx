// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/xkb_lexer.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// xkb_lexer_test.cpp - KEYMAP-LEX-TOKENS (GL-06: our own parser of the XKB keymap text, no external
// keymap library). The lexer is the first atom of the keymap track: it turns the text into tokens
// with line and column, and stops at the first malformed byte. The expected values below are
// written by hand from the format, not read back from the implementation.

using glintfx::xkb::lex_error;
using glintfx::xkb::lex_error_kind;
using glintfx::xkb::lexer;
using glintfx::xkb::token;
using glintfx::xkb::token_kind;

namespace {

struct drained {
    std::vector<token> tokens;      // every token seen before end_of_input or the first error
    std::optional<lex_error> error; // set when the lexer stopped on a malformed input
};

// Drains the lexer. The cap turns a lexer that never reaches end_of_input into a failed check
// instead of a hang.
drained drain(std::string_view source) {
    constexpr std::size_t kCap = 10000;
    lexer lx(source);
    drained out;
    for (std::size_t i = 0; i < kCap; ++i) {
        auto next = lx.next();
        if (!next) {
            out.error = next.error();
            return out;
        }
        out.tokens.push_back(*next);
        if (next->kind == token_kind::end_of_input) {
            return out;
        }
    }
    return out;
}

} // namespace

GLINTFX_TEST(empty_source_gives_only_end_of_input) {
    drained d = drain("");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 1);
    GLINTFX_CHECK(d.tokens.size() == 1 && d.tokens[0].kind == token_kind::end_of_input);
}

GLINTFX_TEST(end_of_input_repeats_after_the_last_token) {
    lexer lx("a");
    const auto skipped = lx.next();
    GLINTFX_CHECK(skipped && skipped->kind == token_kind::identifier);
    auto first = lx.next();
    auto second = lx.next();
    GLINTFX_CHECK(first && first->kind == token_kind::end_of_input);
    GLINTFX_CHECK(second && second->kind == token_kind::end_of_input);
}

GLINTFX_TEST(identifiers_and_braces_come_out_in_order) {
    drained d = drain("xkb_keymap { };");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 5); // xkb_keymap, {, }, ;, end_of_input
    if (d.tokens.size() == 5) {
        GLINTFX_CHECK(d.tokens[0].kind == token_kind::identifier);
        GLINTFX_CHECK(d.tokens[0].text == "xkb_keymap");
        GLINTFX_CHECK(d.tokens[1].kind == token_kind::punctuation && d.tokens[1].symbol == '{');
        GLINTFX_CHECK(d.tokens[2].kind == token_kind::punctuation && d.tokens[2].symbol == '}');
        GLINTFX_CHECK(d.tokens[3].kind == token_kind::punctuation && d.tokens[3].symbol == ';');
        GLINTFX_CHECK(d.tokens[4].kind == token_kind::end_of_input);
    }
}

GLINTFX_TEST(keycode_name_drops_the_angle_brackets) {
    drained d = drain("<AE01> = 24;");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 5); // <AE01>, =, 24, ;, end_of_input
    if (d.tokens.size() == 5) {
        GLINTFX_CHECK(d.tokens[0].kind == token_kind::keycode_name);
        GLINTFX_CHECK(d.tokens[0].text == "AE01");
        GLINTFX_CHECK(d.tokens[1].kind == token_kind::punctuation && d.tokens[1].symbol == '=');
        GLINTFX_CHECK(d.tokens[2].kind == token_kind::number);
        GLINTFX_CHECK(d.tokens[2].text == "24");
    }
}

GLINTFX_TEST(string_keeps_its_bytes_without_the_quotes) {
    // The UTF-8 bytes of "a with tilde" pass through untouched; no escape processing happens.
    drained d = drain("name[Group1]= \"\xc3\xa3\";");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 8); // name, [, Group1, ], =, "...", ;, end_of_input
    if (d.tokens.size() == 8) {
        GLINTFX_CHECK(d.tokens[5].kind == token_kind::string);
        GLINTFX_CHECK(d.tokens[5].text == "\xc3\xa3");
    }
}

GLINTFX_TEST(hex_and_decimal_numbers_keep_their_literal) {
    drained d = drain("0x1F 0 42");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 4);
    if (d.tokens.size() == 4) {
        GLINTFX_CHECK(d.tokens[0].kind == token_kind::number && d.tokens[0].text == "0x1F");
        GLINTFX_CHECK(d.tokens[1].kind == token_kind::number && d.tokens[1].text == "0");
        GLINTFX_CHECK(d.tokens[2].kind == token_kind::number && d.tokens[2].text == "42");
    }
}

GLINTFX_TEST(uppercase_hex_prefix_is_one_number) {
    const drained d = drain("0XaB");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 2); // 0XaB, end_of_input
    if (d.tokens.size() == 2) {
        GLINTFX_CHECK(d.tokens[0].kind == token_kind::number && d.tokens[0].text == "0XaB");
    }
}

GLINTFX_TEST(line_comment_and_block_comment_are_skipped) {
    // Line 3 is " */ b": the b sits at column 5.
    drained d = drain("// line one\n a /* block\n */ b");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 3); // a, b, end_of_input
    if (d.tokens.size() == 3) {
        GLINTFX_CHECK(d.tokens[0].text == "a");
        GLINTFX_CHECK(d.tokens[1].text == "b");
        GLINTFX_CHECK(d.tokens[1].line == 3);
        GLINTFX_CHECK(d.tokens[1].column == 5);
    }
}

GLINTFX_TEST(slash_alone_is_punctuation_and_double_slash_is_a_comment) {
    drained alone = drain("a / b");
    GLINTFX_CHECK(!alone.error.has_value());
    GLINTFX_CHECK(alone.tokens.size() == 4);
    if (alone.tokens.size() == 4) {
        GLINTFX_CHECK(alone.tokens[1].kind == token_kind::punctuation &&
                      alone.tokens[1].symbol == '/');
    }
    const drained commented = drain("a//b");
    GLINTFX_CHECK(!commented.error.has_value());
    GLINTFX_CHECK(commented.tokens.size() == 2); // a, end_of_input
}

GLINTFX_TEST(positions_are_one_based_and_lines_advance_on_newline) {
    drained d = drain("a\n  bc");
    GLINTFX_CHECK(d.tokens.size() == 3);
    if (d.tokens.size() == 3) {
        GLINTFX_CHECK(d.tokens[0].line == 1 && d.tokens[0].column == 1);
        GLINTFX_CHECK(d.tokens[1].line == 2 && d.tokens[1].column == 3);
    }
}

GLINTFX_TEST(carriage_return_line_feed_counts_one_line) {
    drained d = drain("a\r\nb");
    GLINTFX_CHECK(d.tokens.size() == 3);
    if (d.tokens.size() == 3) {
        GLINTFX_CHECK(d.tokens[1].line == 2 && d.tokens[1].column == 1);
    }
}

GLINTFX_TEST(token_text_is_a_view_into_the_source) {
    const std::string_view source = "xkb_symbols";
    drained d = drain(source);
    GLINTFX_CHECK(d.tokens.size() == 2);
    if (d.tokens.size() == 2) {
        GLINTFX_CHECK(d.tokens[0].text.data() == source.data());
        GLINTFX_CHECK(d.tokens[0].text.size() == source.size());
    }
}

GLINTFX_TEST(realistic_fragment_yields_the_hand_counted_tokens) {
    // Hand count: xkb_symbols, "basic", {, key, <AE01>, {, [, 1, ",", exclam, ], }, ;, }, ;, end.
    const drained d = drain("xkb_symbols\"basic\" { key <AE01> { [ 1, exclam ] }; };");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 16);
}

GLINTFX_TEST(unterminated_string_reports_the_opening_quote) {
    drained d = drain("a \"abc");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::unterminated_string);
        GLINTFX_CHECK(d.error->line == 1 && d.error->column == 3);
    }
}

GLINTFX_TEST(string_across_a_line_break_is_an_error) {
    drained d = drain("\"a\nb\"");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::string_line_break);
        GLINTFX_CHECK(d.error->line == 1 && d.error->column == 1);
    }
}

GLINTFX_TEST(unterminated_block_comment_reports_its_start) {
    drained d = drain("a\n  /* never closed");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::unterminated_comment);
        GLINTFX_CHECK(d.error->line == 2 && d.error->column == 3);
    }
}

GLINTFX_TEST(hash_starts_a_comment_that_runs_to_the_end_of_the_line) {
    const drained d = drain("a # \" <\nb #no newline");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 3); // a, b, end_of_input
    if (d.tokens.size() == 3) {
        GLINTFX_CHECK(d.tokens[1].text == "b");
        GLINTFX_CHECK(d.tokens[1].line == 2 && d.tokens[1].column == 1);
    }
}

GLINTFX_TEST(a_byte_outside_the_format_is_reported_where_it_stands) {
    const drained d = drain("a @");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::invalid_character);
        GLINTFX_CHECK(d.error->line == 1 && d.error->column == 3);
    }
}

GLINTFX_TEST(unterminated_keycode_name_reports_the_angle_bracket) {
    drained d = drain("<AE01");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::unterminated_keycode_name);
        GLINTFX_CHECK(d.error->column == 1);
    }
}

GLINTFX_TEST(empty_keycode_name_is_a_token_with_empty_text) {
    const drained d = drain("<>");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 2); // <>, end_of_input
    if (d.tokens.size() == 2) {
        GLINTFX_CHECK(d.tokens[0].kind == token_kind::keycode_name);
        GLINTFX_CHECK(d.tokens[0].text.empty());
    }
}

GLINTFX_TEST(keycode_name_accepts_every_printable_character_but_the_closing_bracket) {
    const drained volume = drain("<VOL+> <VOL->");
    GLINTFX_CHECK(!volume.error.has_value());
    GLINTFX_CHECK(volume.tokens.size() == 3);
    if (volume.tokens.size() == 3) {
        GLINTFX_CHECK(volume.tokens[0].text == "VOL+");
        GLINTFX_CHECK(volume.tokens[1].text == "VOL-");
    }
    std::size_t accepted = 0;
    for (char c = '!'; c <= '~'; ++c) {
        if (c == '>') {
            continue;
        }
        const char source[] = {'<', c, '>'};
        const drained d = drain(std::string_view(source, sizeof source));
        accepted += !d.error && d.tokens.size() == 2 && d.tokens[0].text == std::string_view(&c, 1);
    }
    GLINTFX_CHECK(accepted == 93); // 94 printable ASCII characters minus '>'
}

GLINTFX_TEST(a_final_nul_ends_the_input) {
    using namespace std::string_view_literals;
    for (const std::string_view source : {"a\0"sv, "a # c\0"sv, "a // c\0"sv}) {
        const drained d = drain(source);
        GLINTFX_CHECK(!d.error.has_value());
        GLINTFX_CHECK(d.tokens.size() == 2); // a, end_of_input
    }
}

GLINTFX_TEST(a_nul_before_the_last_byte_is_still_an_error) {
    using namespace std::string_view_literals;
    for (const std::string_view source : {"a\0b"sv, "a\0\0"sv}) {
        const drained d = drain(source);
        GLINTFX_CHECK(d.error.has_value());
        if (d.error) {
            GLINTFX_CHECK(d.error->kind == lex_error_kind::invalid_character);
            GLINTFX_CHECK(d.error->column == 2);
        }
    }
}

GLINTFX_TEST(a_nul_inside_a_comment_is_skipped_with_the_comment) {
    using namespace std::string_view_literals;
    for (const std::string_view source : {"a # c\0d\nb"sv, "a // c\0d\nb"sv, "a /* c\0d */ b"sv}) {
        const drained d = drain(source);
        GLINTFX_CHECK(!d.error.has_value());
        GLINTFX_CHECK(d.tokens.size() == 3); // a, b, end_of_input
        if (d.tokens.size() == 3) {
            GLINTFX_CHECK(d.tokens[1].text == "b");
        }
    }
}

GLINTFX_TEST(a_nul_inside_a_string_is_kept_as_a_byte_of_it) {
    using namespace std::string_view_literals;
    const drained d = drain("\"a\0b\""sv);
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 2); // "a\0b", end_of_input
    if (d.tokens.size() == 2) {
        GLINTFX_CHECK(d.tokens[0].kind == token_kind::string);
        GLINTFX_CHECK(d.tokens[0].text == "a\0b"sv);
    }
}

GLINTFX_TEST(escaped_quote_does_not_close_the_string) {
    const drained d = drain("\"a\\\"b\" \"c\\\\\" d");
    GLINTFX_CHECK(!d.error.has_value());
    GLINTFX_CHECK(d.tokens.size() == 4); // "a\"b", "c\\", d, end_of_input
    if (d.tokens.size() == 4) {
        GLINTFX_CHECK(d.tokens[0].text == "a\\\"b"); // bytes as written, not decoded
        GLINTFX_CHECK(d.tokens[1].text == "c\\\\");
        GLINTFX_CHECK(d.tokens[2].text == "d");
    }
}

GLINTFX_TEST(trailing_backslash_leaves_the_string_unterminated) {
    for (const std::string_view source : {"\"abc\\", "\"abc\\\""}) {
        const drained d = drain(source);
        GLINTFX_CHECK(d.error.has_value());
        if (d.error) {
            GLINTFX_CHECK(d.error->kind == lex_error_kind::unterminated_string);
        }
    }
}

GLINTFX_TEST(backslash_does_not_carry_a_string_across_a_line_break) {
    const drained d = drain("\"a\\\nb\"");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::string_line_break);
    }
}

GLINTFX_TEST(space_inside_keycode_name_is_an_error_at_that_space) {
    drained d = drain("<A E>");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::invalid_keycode_name_character);
        GLINTFX_CHECK(d.error->column == 3);
    }
}

GLINTFX_TEST(del_inside_keycode_name_is_an_error_at_that_byte) {
    const drained d = drain("<A\x7f>");
    GLINTFX_CHECK(d.error.has_value());
    if (d.error) {
        GLINTFX_CHECK(d.error->kind == lex_error_kind::invalid_keycode_name_character);
        GLINTFX_CHECK(d.error->column == 3);
    }
}

GLINTFX_TEST(malformed_numbers_are_errors_at_their_start) {
    drained bare_hex = drain("0x");
    GLINTFX_CHECK(bare_hex.error.has_value());
    if (bare_hex.error) {
        GLINTFX_CHECK(bare_hex.error->kind == lex_error_kind::malformed_number);
        GLINTFX_CHECK(bare_hex.error->column == 1);
    }
    drained glued = drain("x 12abc");
    GLINTFX_CHECK(glued.error.has_value());
    if (glued.error) {
        GLINTFX_CHECK(glued.error->kind == lex_error_kind::malformed_number);
        GLINTFX_CHECK(glued.error->column == 3);
    }
}

GLINTFX_TEST(error_is_sticky_and_the_stream_is_not_resumed) {
    lexer lx("@ a");
    auto first = lx.next();
    auto second = lx.next();
    GLINTFX_CHECK(!first && first.error().kind == lex_error_kind::invalid_character);
    GLINTFX_CHECK(!second && second.error().kind == lex_error_kind::invalid_character);
}

GLINTFX_TEST(unterminated_comment_error_repeats) {
    lexer lx("a /* b");
    const auto word = lx.next();
    auto first = lx.next();
    auto second = lx.next();
    GLINTFX_CHECK(word && word->kind == token_kind::identifier);
    GLINTFX_CHECK(!first && first.error().kind == lex_error_kind::unterminated_comment);
    GLINTFX_CHECK(!second && second.error().kind == lex_error_kind::unterminated_comment);
    GLINTFX_CHECK(!second && second.error().line == 1 && second.error().column == 3);
}

GLINTFX_TEST(tokens_before_an_error_are_all_delivered) {
    const drained d = drain("a b @");
    GLINTFX_CHECK(d.tokens.size() == 2);
    GLINTFX_CHECK(d.error.has_value());
}

namespace {

// True when the stream stops (end of input or error) within size + 1 tokens: every token but the
// last one has to consume at least one byte.
bool stops_within_its_size(std::string_view source) {
    lexer lx(source);
    for (std::size_t i = 0; i <= source.size(); ++i) {
        const auto next = lx.next();
        if (!next || next->kind == token_kind::end_of_input) {
            return true;
        }
    }
    return false;
}

} // namespace

GLINTFX_TEST(every_byte_value_lets_the_stream_stop) {
    std::size_t swept = 0;
    std::size_t stopped = 0;
    for (int byte = 0; byte < 256; ++byte) {
        // Alone, and as the first byte inside each construct that has its own loop.
        for (const std::string_view opening :
             {"", "a ", "\"", "\"\\", "<", "//", "/*", "#", "0x"}) {
            std::string source(opening);
            source += static_cast<char>(byte);
            ++swept;
            stopped += stops_within_its_size(source);
        }
    }
    GLINTFX_CHECK(swept == std::size_t{256} * 9);
    GLINTFX_CHECK(stopped == swept);
}

GLINTFX_TEST(every_truncated_prefix_lets_the_stream_stop) {
    const std::string_view source =
        "xkb_keymap \"a\\\"b\" { // c\n# d\n /* e */ key <VOL+> <> { [ 0x2A, 7 ] }; };";
    std::size_t swept = 0;
    std::size_t stopped = 0;
    for (std::size_t length = 0; length <= source.size(); ++length) {
        ++swept;
        stopped += stops_within_its_size(source.substr(0, length));
    }
    GLINTFX_CHECK(swept == source.size() + 1);
    GLINTFX_CHECK(stopped == swept);
}
