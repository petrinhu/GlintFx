// SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include <glintfx/gfss/token.hpp>
#include <glintfx/gfss/tokenizer.hpp>

#include "gfss/diagnostic_vocabulary.hpp"
#include "gfss/token_progress_guard.hpp"
#include "gfss/token_progress_recovery.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_tokenizer_test.cpp - GFSS-TOKEN (TODO.md, GODS_LAWS.md GL-20):
// the TDD red/green witness for glintfx::style::gltfx_gfss_next_token()/
// gltfx_gfss_tokenize() - see tokenizer.hpp's own header comment for
// the design (two-layer API, why this never returns gltfx_rslt<T>) and
// token.hpp's for the CSS Syntax Module Level 3 source of the 25-class
// vocabulary this file enumerates CLOSED (GODS_LAWS.md GL-40).

namespace {

using glintfx::style::gltfx_gfss_token;
using glintfx::style::gltfx_gfss_token_kind;
using glintfx::style::gltfx_gfss_tokenize;
using glintfx::style::detail::count_owned_by;
using glintfx::style::detail::gfss_diagnostic_producer;

// --- per-token-class production slice --------------------------------

struct kind_sample {
    // Default member initializers, not a user-declared constructor
    // (which would forfeit aggregate-init at every row of k_samples
    // below) - the same cppcheck uninitMemberVarNoCtor fix
    // src/core/err_code.cpp's own k_table already applies: the
    // checker cannot see that aggregate init already sets every field
    // at every use site.
    std::string_view source;
    gltfx_gfss_token_kind expected_kind = gltfx_gfss_token_kind::eof;
    std::string_view expected_lexeme;
};

// ENUMERATION, not a directed sample (GODS_LAWS.md GL-27/GL-40): one row
// per CSS Syntax Module Level 3 token class (see token.hpp's own
// header comment for the source), in the SAME order token.hpp declares
// the enum, so a class added there without a row here is easy to
// spot on review. std::array size is checked against the enum's own
// known cardinality (25) below, not assumed.
constexpr std::array<kind_sample, 25> k_samples{{
    {"foo", gltfx_gfss_token_kind::ident, "foo"},
    {"foo(", gltfx_gfss_token_kind::function, "foo("},
    {"@media", gltfx_gfss_token_kind::at_keyword, "@media"},
    {"#a1", gltfx_gfss_token_kind::hash, "#a1"},
    {"'abc'", gltfx_gfss_token_kind::string, "'abc'"},
    {"'abc\n", gltfx_gfss_token_kind::bad_string, "'abc"},
    {"url(foo.png)", gltfx_gfss_token_kind::url, "url(foo.png)"},
    {"url(foo bar)", gltfx_gfss_token_kind::bad_url, "url(foo bar)"},
    {"^", gltfx_gfss_token_kind::delim, "^"},
    {"42", gltfx_gfss_token_kind::number, "42"},
    {"42%", gltfx_gfss_token_kind::percentage, "42%"},
    {"42px", gltfx_gfss_token_kind::dimension, "42px"},
    {"   ", gltfx_gfss_token_kind::whitespace, "   "},
    {"<!--", gltfx_gfss_token_kind::cdo, "<!--"},
    {"-->", gltfx_gfss_token_kind::cdc, "-->"},
    {":", gltfx_gfss_token_kind::colon, ":"},
    {";", gltfx_gfss_token_kind::semicolon, ";"},
    {",", gltfx_gfss_token_kind::comma, ","},
    {"[", gltfx_gfss_token_kind::open_square, "["},
    {"]", gltfx_gfss_token_kind::close_square, "]"},
    {"(", gltfx_gfss_token_kind::open_paren, "("},
    {")", gltfx_gfss_token_kind::close_paren, ")"},
    {"{", gltfx_gfss_token_kind::open_curly, "{"},
    {"}", gltfx_gfss_token_kind::close_curly, "}"},
    {"", gltfx_gfss_token_kind::eof, ""},
}};

} // namespace

GLINTFX_TEST(gltfx_gfss_tokenize_produces_every_one_of_the_25_closed_token_classes) {
    // GODS_LAWS.md GL-40 achado 1 of 26/08/2026: this used to compare
    // against a hand-copied literal (25) that had no link to
    // token.hpp's own enum - a 26th value added there compiled clean
    // and this static_assert kept passing. gltfx_gfss_token_kind_count
    // is mechanically counted from the SAME list the enum itself is
    // generated from (token.hpp's GLINTFX_GFSS_TOKEN_KIND_LIST), so a
    // class added to the enum without a row added HERE now fails to
    // compile instead of passing silently.
    constexpr std::size_t k_expected_count = glintfx::style::gltfx_gfss_token_kind_count;
    static_assert(k_samples.size() == k_expected_count,
                  "GODS_LAWS.md GL-40: this table IS the closed enumeration - one row per "
                  "CSS Syntax Module Level 3 token class, never a sampled subset");

    std::size_t checked = 0;
    for (const kind_sample &sample : k_samples) {
        const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(sample.source).value();
        GLINTFX_CHECK(!tokens.empty());
        if (!tokens.empty()) {
            GLINTFX_CHECK(tokens.front().kind == sample.expected_kind);
            GLINTFX_CHECK(tokens.front().lexeme == sample.expected_lexeme);
        }
        ++checked;
    }
    // GODS_LAWS.md GL-40: zero checked would be a floor violation, not
    // a pass - the count is printed even when every case is green.
    GLINTFX_CHECK_EQ(checked, k_expected_count);
    std::println("gltfx_gfss_tokenize_produces_every_one_of_the_25_closed_token_classes: {} "
                 "token class(es) checked",
                 checked);
}

// --- the third diagnostic field: line, column, "what was expected" ---

GLINTFX_TEST(gltfx_gfss_tokenize_reports_no_diagnostic_on_a_well_formed_token) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("foo").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.front().diagnostic.expected.empty());
        GLINTFX_CHECK_EQ(tokens.front().diagnostic.line, static_cast<std::uint32_t>(0));
        GLINTFX_CHECK_EQ(tokens.front().diagnostic.column, static_cast<std::uint32_t>(0));
    }
}

GLINTFX_TEST(gltfx_gfss_tokenize_bad_string_from_embedded_newline_expects_closing_quote) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("'abc\n").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.front().kind == gltfx_gfss_token_kind::bad_string);
        GLINTFX_CHECK(tokens.front().diagnostic.expected == std::string_view{"closing_quote"});
    }
}

// The SAME missing-closing-quote condition, but hit via EOF instead of
// an embedded newline - CSS Syntax Module Level 3 section 4.3.5 keeps
// the token kind as <string-token> here (NOT <bad-string-token>,
// unlike the newline case above), while still calling it a parse
// error. Proves this module's diagnostic is attached on BOTH paths
// even though only one of them changes the token's own kind.
GLINTFX_TEST(
    gltfx_gfss_tokenize_unterminated_string_at_eof_stays_string_but_expects_closing_quote) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("'abc").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.front().kind == gltfx_gfss_token_kind::string);
        GLINTFX_CHECK(tokens.front().diagnostic.expected == std::string_view{"closing_quote"});
    }
}

GLINTFX_TEST(gltfx_gfss_tokenize_bad_url_expects_closing_parenthesis) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("url(foo bar)").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.front().kind == gltfx_gfss_token_kind::bad_url);
        GLINTFX_CHECK(tokens.front().diagnostic.expected ==
                      std::string_view{"closing_parenthesis"});
    }
}

// 4.3.1's own U+005C branch: a lone backslash immediately followed by
// a newline is NOT a valid escape (4.3.8: "if the second code point is
// a newline, return false") - this is a <delim-token> carrying its own
// diagnostic, and the newline itself is left for the NEXT call to
// read as its own <whitespace-token> ("reconsume", never double-count).
GLINTFX_TEST(gltfx_gfss_tokenize_lone_backslash_before_newline_is_delim_expecting_escape_sequence) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("\\\nfoo").value();
    GLINTFX_CHECK(tokens.size() >= 3);
    if (tokens.size() >= 3) {
        GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::delim);
        GLINTFX_CHECK(tokens[0].lexeme == std::string_view{"\\"});
        GLINTFX_CHECK(tokens[0].diagnostic.expected == std::string_view{"escape_sequence"});
        GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::whitespace);
        GLINTFX_CHECK(tokens[2].kind == gltfx_gfss_token_kind::ident);
    }
}

// --- comments are skipped, never their own token kind -----------------

GLINTFX_TEST(gltfx_gfss_tokenize_skips_comments_between_real_tokens) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("/* a comment */foo").value();
    GLINTFX_CHECK(tokens.size() == 2); // ident "foo", then EOF - the comment produces NOTHING
    if (tokens.size() == 2) {
        GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::ident);
        GLINTFX_CHECK(tokens[0].lexeme == std::string_view{"foo"});
        GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::eof);
    }
}

// GFSS-COMMENT-DIAG (TODO.md, GODS_LAWS.md GL-28's own "linha aceita em
// silencio e o defeito que o lider mandou eliminar"): 4.3.2's own EOF
// branch (a comment that runs into the end of input before its own
// "*/" is found) used to produce NOTHING - no token, no diagnostic, the
// consumer's own malformed source accepted in total silence.
// skip_comments() (tokenizer.cpp) now ends the stream with a single
// diagnosed <EOF-token>, the SAME shape recover_from_forward_progress_
// violation() (token_progress_recovery.hpp) already uses for the
// internal-defect case - here for a genuine CONSUMER input error, never
// glintfx's own.
GLINTFX_TEST(gltfx_gfss_tokenize_unterminated_comment_at_eof_expects_closing_comment) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("/* unterminated").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.front().kind == gltfx_gfss_token_kind::eof);
        GLINTFX_CHECK(tokens.front().diagnostic.expected == std::string_view{"closing_comment"});
        // THE OPENING "/*", NOT EOF (this fatia's own service order,
        // TODO.md, verbatim): the consumer needs to know WHERE it forgot
        // to close the comment, not where the file happened to end.
        GLINTFX_CHECK_EQ(tokens.front().diagnostic.line, static_cast<std::uint32_t>(1));
        GLINTFX_CHECK_EQ(tokens.front().diagnostic.column, static_cast<std::uint32_t>(1));
    }
}

// SAME condition, but the comment does NOT open at column 1 - proves
// the diagnosed position is the comment's own "/*", not a hard-coded
// "start of source" that would coincidentally match the test above.
GLINTFX_TEST(gltfx_gfss_tokenize_unterminated_comment_diagnostic_points_at_its_own_opening_slash) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("a; /* unterminated").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.back().kind == gltfx_gfss_token_kind::eof);
        GLINTFX_CHECK(tokens.back().diagnostic.expected == std::string_view{"closing_comment"});
        GLINTFX_CHECK_EQ(tokens.back().diagnostic.line, static_cast<std::uint32_t>(1));
        // "a; " is 3 code points (columns 1-3), the space at column 3 is
        // consumed as its own <whitespace-token> BEFORE skip_comments()
        // ever runs again, so the comment's own "/" starts at column 4.
        GLINTFX_CHECK_EQ(tokens.back().diagnostic.column, static_cast<std::uint32_t>(4));
    }
}

// SEVERAL well-formed comments IN A ROW, then an unterminated one: the
// diagnosed position is the LAST comment's own opening, never the
// first - proves skip_comments()'s own `while` loop re-captures the
// opening position on every iteration instead of remembering only the
// very first one.
GLINTFX_TEST(
    gltfx_gfss_tokenize_unterminated_comment_after_several_well_formed_ones_points_at_the_last) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("/*ok*//*ok*//*bad").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.front().kind == gltfx_gfss_token_kind::eof);
        GLINTFX_CHECK(tokens.front().diagnostic.expected == std::string_view{"closing_comment"});
        GLINTFX_CHECK_EQ(tokens.front().diagnostic.line, static_cast<std::uint32_t>(1));
        // "/*ok*/" (6) + "/*ok*/" (6) = 12 code points before the third
        // comment's own opening "/" - 1-based column, so 13.
        GLINTFX_CHECK_EQ(tokens.front().diagnostic.column, static_cast<std::uint32_t>(13));
    }
}

// --- position tracking: line/column, and a code-point-aware ident ----

GLINTFX_TEST(gltfx_gfss_tokenize_tracks_line_and_column_across_a_newline) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("a\nb").value();
    GLINTFX_CHECK(tokens.size() >= 3);
    if (tokens.size() >= 3) {
        GLINTFX_CHECK_EQ(tokens[0].line, static_cast<std::uint32_t>(1));
        GLINTFX_CHECK_EQ(tokens[0].column, static_cast<std::uint32_t>(1));
        GLINTFX_CHECK_EQ(tokens[1].line,
                         static_cast<std::uint32_t>(1)); // the newline STARTS on line 1
        GLINTFX_CHECK_EQ(tokens[1].column, static_cast<std::uint32_t>(2));
        GLINTFX_CHECK_EQ(tokens[2].line, static_cast<std::uint32_t>(2)); // "b" is on the NEXT line
        GLINTFX_CHECK_EQ(tokens[2].column, static_cast<std::uint32_t>(1));
    }
}

// A two-byte UTF-8 ident-start code point (U+00E9 LATIN SMALL LETTER E
// WITH ACUTE, "e" with an accent) is still ONE ident code point per
// CSS Syntax Module Level 3's "non-ASCII code point" definition
// (section 4.2: any value >= U+0080) - proves cursor_ops.hpp's
// multi-byte advance keeps the WHOLE ident sequence (and the token
// after it) inside one contiguous lexeme instead of splitting mid
// code point.
GLINTFX_TEST(gltfx_gfss_tokenize_treats_a_multibyte_utf8_code_point_as_one_ident_code_point) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("caf\xC3\xA9 42").value();
    GLINTFX_CHECK(tokens.size() >= 4);
    if (tokens.size() >= 4) {
        GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::ident);
        GLINTFX_CHECK(tokens[0].lexeme == std::string_view{"caf\xC3\xA9"});
        GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::whitespace);
        GLINTFX_CHECK(tokens[2].kind == gltfx_gfss_token_kind::number);
    }
}

// --- 4.3.12 "Consume a number": sign, fraction and exponent ----------
//
// Found MISSING by this fatia's own mutation-testing pass (GODS_LAWS.md
// GL-40's "prove the mutant reaches the code" discipline turned outward
// on the test suite itself, not just on ONE function): the closed-
// enumeration table above only ever fed consume_number() a bare "42",
// which never exercises consume_optional_sign()/consume_optional_
// fraction()/consume_optional_exponent() at all - a mutant that no-ops
// any of the three (lexical_rules.cpp) would have passed the WHOLE
// suite silently before this test existed.
GLINTFX_TEST(gltfx_gfss_tokenize_number_with_sign_fraction_and_exponent) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("-3.5e-2").value();
    GLINTFX_CHECK(!tokens.empty());
    if (!tokens.empty()) {
        GLINTFX_CHECK(tokens.front().kind == gltfx_gfss_token_kind::number);
        GLINTFX_CHECK(tokens.front().lexeme == std::string_view{"-3.5e-2"});
    }
}

// --- the zero-progress guard's own predicate (GODS_LAWS.md GL-40
// achado 2 of 26/08/2026) --------------------------------------------
//
// token_progress_guard.hpp's own header comment has the full
// rationale: this exercises the VIOLATION directly, with hand-picked
// offsets, instead of needing a genuinely broken dispatch_token()
// committed anywhere in the tree. The three rows below are the three
// shapes gltfx_gfss_next_token() actually calls this predicate with:
// a normal non-eof production that advanced (true), the <EOF-token>
// case where "no advance" is CORRECT, not a violation (true), and the
// one case this guard exists to catch - a non-eof kind reported at the
// SAME offset it started (false).
GLINTFX_TEST(token_made_forward_progress_true_when_a_non_eof_token_advances_the_cursor) {
    using glintfx::style::detail::token_made_forward_progress;
    GLINTFX_CHECK(token_made_forward_progress(gltfx_gfss_token_kind::number, 5, 6));
}

GLINTFX_TEST(token_made_forward_progress_true_at_eof_even_with_zero_advance) {
    using glintfx::style::detail::token_made_forward_progress;
    GLINTFX_CHECK(token_made_forward_progress(gltfx_gfss_token_kind::eof, 5, 5));
}

GLINTFX_TEST(token_made_forward_progress_false_on_a_non_eof_token_at_the_same_offset) {
    using glintfx::style::detail::token_made_forward_progress;
    GLINTFX_CHECK(!token_made_forward_progress(gltfx_gfss_token_kind::number, 5, 5));
}

// --- a realistic multi-token slice, the shape a real gfss declaration
// will eventually be parsed from -------------------------------------

// --- GFSS-TOKEN, GODS_LAWS.md GL-40 CRITICO that reproved commit
// 95c0f20: the consumer must receive a SIGNAL, never a plausible-but-
// false token, on internal defect ------------------------------------
//
// T1: the recovery atom itself (src/gfss/token_progress_recovery.hpp),
// exercised with a HAND-PICKED violation on a REAL cursor over REAL
// source - offsets chosen so the cursor sits mid-buffer (as it would
// after a real dispatch_token() zero-progress violation), not a
// throwaway empty string. Asserts the WHOLE token: kind, diagnostic
// (both non-empty AND equal to the one true identifier), position,
// empty lexeme, and the cursor pinned at source.size(). Then calls the
// REAL gltfx_gfss_next_token() on that now-pinned cursor and proves
// the flow STAYS terminated - genuine <EOF-token>, false - which is
// the guarantee that has to hold for ANY shape of caller loop, not
// just the one this test happens to write.
GLINTFX_TEST(recover_from_forward_progress_violation_signals_the_consumer_not_a_plausible_token) {
    using glintfx::style::gltfx_gfss_cursor;
    using glintfx::style::detail::k_expected_internal_tokenizer_defect;
    using glintfx::style::detail::recover_from_forward_progress_violation;

    constexpr std::string_view source{"-3.5e-2"};
    constexpr std::uint32_t violation_line = 1;
    constexpr std::uint32_t violation_column = 3;
    gltfx_gfss_cursor cursor{
        .source = source, .byte_offset = 2, .line = violation_line, .column = violation_column};

    const gltfx_gfss_token recovered =
        recover_from_forward_progress_violation(cursor, violation_line, violation_column);

    GLINTFX_CHECK(recovered.kind == gltfx_gfss_token_kind::eof);
    GLINTFX_CHECK(!recovered.diagnostic.expected.empty());
    GLINTFX_CHECK(recovered.diagnostic.expected == k_expected_internal_tokenizer_defect);
    GLINTFX_CHECK(recovered.diagnostic.expected == std::string_view{"internal_tokenizer_defect"});
    GLINTFX_CHECK_EQ(recovered.diagnostic.line, violation_line);
    GLINTFX_CHECK_EQ(recovered.diagnostic.column, violation_column);
    GLINTFX_CHECK(recovered.lexeme.empty());
    GLINTFX_CHECK_EQ(cursor.byte_offset, source.size());

    gltfx_gfss_token next{};
    const bool has_more = glintfx::style::gltfx_gfss_next_token(cursor, next);
    GLINTFX_CHECK(!has_more);
    GLINTFX_CHECK(next.kind == gltfx_gfss_token_kind::eof);
}

// T2: the vocabulary is enumerated CLOSED (GODS_LAWS.md GL-40's "the
// space is small, enumerate it whole", not a search of what call sites
// happen to use), every identifier obeys R7 (docs/api-conventions.md:
// snake_case, no space, never a sentence), and every one of the
// TOKENIZER's OWN four is PRODUCED for real - the three spec-driven
// ones via directed malformed input, the internal one via the
// recovery atom.
//
// EIGHT MORE IDENTIFIERS LIVE IN THIS SAME LIST SINCE 27/08/2026 (the
// project leader's decision to consolidate every gfss diagnostic into
// ONE list, GODS_LAWS.md GL-27 - GFSS-SEL-PARSE-CORE's own commit added
// six of them; GFSS-VALUE's own value_parse.cpp added two more,
// component_value/known_length_unit, on 28/08/2026), and this file
// does NOT prove any of those eight produced - that is gfss_selector_
// parse_test.cpp's own job for its six, and gfss_value_test.cpp's own
// job for its two (both are layers above THIS tokenizer, which this
// test binary does not even link). The static_assert below still
// counts the WHOLE list (12, not 4): this test's own closed-
// enumeration sweep (snake_case, no space, non-empty) below is a
// property EVERY identifier must hold regardless of which layer
// produces it, so it stays correct un-narrowed; only the four DIRECTED
// production checks further down are scoped to what this binary can
// actually exercise.
// GFSS-VOCAB-BIND (TODO.md, GODS_LAWS.md GL-40): this used to be
// static_assert(k_expected_vocabulary_count == 12, ...) - a human
// tripwire, not a mechanical binding. Bumping that literal by hand
// proved the LIST's total size changed, but nothing tied the bump to
// this file actually PROVING a new tokenizer identifier's production -
// an identifier could be added to diagnostic_vocabulary.hpp, the
// literal bumped, and diagnostic_vocabulary_is_enumerated_closed_and_
// every_identifier_is_produced below would keep passing, having proven
// only FORMAT (snake_case, non-empty) for it, never a real diagnostic.
// diagnostic_vocabulary.hpp now tags every entry with the producer that
// owns it and exposes count_owned_by() - counted MECHANICALLY from that
// SAME list, the same technique gltfx_gfss_token_kind_count (token.hpp)
// already uses. k_tokenizer_diagnostic_samples below is this file's own
// directed-production table for the tokenizer's three source-driven
// diagnostics; the static_assert ties its size (plus the one identifier
// only reachable through the recovery atom directly, see the comment on
// the table below) to count_owned_by(tokenizer) - an identifier added to
// the shared list under gfss_diagnostic_producer::tokenizer with no
// matching row here now FAILS TO COMPILE.
namespace {
struct diagnostic_sample {
    std::string_view source;
    std::string_view expected_identifier;
};

// The FOUR tokenizer-owned diagnostics reachable through a single call
// to gltfx_gfss_tokenize() - closing_quote (4.3.5), closing_parenthesis
// (4.3.6's own bad-url path), escape_sequence (4.3.1's own U+005C
// branch) and closing_comment (GFSS-COMMENT-DIAG, TODO.md: 4.3.2's own
// EOF branch, previously silent - see skip_comments()'s own header
// comment in tokenizer.cpp). internal_tokenizer_defect, the fifth
// tokenizer-owned identifier, is deliberately NOT reachable this way
// (token_progress_recovery.hpp's own header comment: it fires only on
// an internal forward-progress violation, provoked directly via the
// recovery atom, never through a source string) - it is the "+ 1" in
// the static_assert below, proven for real by recover_from_forward_
// progress_violation_signals_the_consumer_not_a_plausible_token above
// and by this test's own direct-recovery block further down.
constexpr std::array<diagnostic_sample, 4> k_tokenizer_diagnostic_samples{{
    {"'abc\n", glintfx::style::detail::k_expected_closing_quote},
    {"url(foo bar)", glintfx::style::detail::k_expected_closing_parenthesis},
    {"\\\nfoo", glintfx::style::detail::k_expected_escape_sequence},
    {"/* unterminated", glintfx::style::detail::k_expected_closing_comment},
}};

static_assert(k_tokenizer_diagnostic_samples.size() + 1 ==
                  count_owned_by(gfss_diagnostic_producer::tokenizer),
              "GODS_LAWS.md GL-40 (GFSS-VOCAB-BIND): diagnostic_vocabulary.hpp's tokenizer-owned "
              "identifiers changed - add a directed production row to "
              "k_tokenizer_diagnostic_samples above (or account for it in the +1 if it can only "
              "be reached via the recovery atom directly); this does not compile otherwise");
} // namespace

GLINTFX_TEST(diagnostic_vocabulary_is_enumerated_closed_and_every_identifier_is_produced) {
    using glintfx::style::detail::k_expected_vocabulary;
    using glintfx::style::detail::k_expected_vocabulary_count;
    using glintfx::style::detail::recover_from_forward_progress_violation;

    std::size_t swept = 0;
    for (const std::string_view identifier : k_expected_vocabulary) {
        GLINTFX_CHECK(!identifier.empty());
        bool is_snake_case = true;
        for (const char ch : identifier) {
            const bool is_lower = ch >= 'a' && ch <= 'z';
            const bool is_digit_char = ch >= '0' && ch <= '9';
            const bool is_underscore = ch == '_';
            if (!is_lower && !is_digit_char && !is_underscore) {
                is_snake_case = false;
                break;
            }
        }
        GLINTFX_CHECK(is_snake_case);
        GLINTFX_CHECK(identifier.find(' ') == std::string_view::npos);
        ++swept;
    }
    // GODS_LAWS.md GL-40: zero swept is a floor violation, never a pass.
    GLINTFX_CHECK(swept > 0);
    GLINTFX_CHECK_EQ(swept, k_expected_vocabulary_count);
    std::println("diagnostic_vocabulary_is_enumerated_closed_and_every_identifier_is_produced: "
                 "{} identifier(s) swept",
                 swept);

    // The tokenizer's own three source-driven diagnostics - looped from
    // k_tokenizer_diagnostic_samples above, the SAME table the
    // static_assert above binds to count_owned_by(tokenizer), so this
    // loop and that compile-time floor can never silently disagree.
    std::size_t tokenizer_produced = 0;
    for (const diagnostic_sample &sample : k_tokenizer_diagnostic_samples) {
        const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(sample.source).value();
        GLINTFX_CHECK(!tokens.empty());
        if (!tokens.empty()) {
            GLINTFX_CHECK(tokens.front().diagnostic.expected == sample.expected_identifier);
        }
        ++tokenizer_produced;
    }
    GLINTFX_CHECK_EQ(tokenizer_produced, k_tokenizer_diagnostic_samples.size());
    {
        glintfx::style::gltfx_gfss_cursor cursor{
            .source = "x", .byte_offset = 0, .line = 1, .column = 1};
        const gltfx_gfss_token recovered = recover_from_forward_progress_violation(cursor, 1, 1);
        GLINTFX_CHECK(recovered.diagnostic.expected ==
                      std::string_view{"internal_tokenizer_defect"});
        ++tokenizer_produced; // the fourth, accounted for by the "+ 1" above.
    }
    GLINTFX_CHECK_EQ(tokenizer_produced, count_owned_by(gfss_diagnostic_producer::tokenizer));
}

GLINTFX_TEST(gltfx_gfss_tokenize_a_short_declaration_like_slice) {
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize("color: red;").value();
    // ident "color", colon, whitespace, ident "red", semicolon, EOF.
    GLINTFX_CHECK(tokens.size() == 6);
    if (tokens.size() == 6) {
        GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::ident);
        GLINTFX_CHECK(tokens[0].lexeme == std::string_view{"color"});
        GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::colon);
        GLINTFX_CHECK(tokens[2].kind == gltfx_gfss_token_kind::whitespace);
        GLINTFX_CHECK(tokens[3].kind == gltfx_gfss_token_kind::ident);
        GLINTFX_CHECK(tokens[3].lexeme == std::string_view{"red"});
        GLINTFX_CHECK(tokens[4].kind == gltfx_gfss_token_kind::semicolon);
        GLINTFX_CHECK(tokens[5].kind == gltfx_gfss_token_kind::eof);
    }
}

// --- D-WP1-0121: CR, FF and CR LF are line breaks (CSS Syntax 3 s3.3) -
//
// Oracle: CSS Syntax Module Level 3 (https://www.w3.org/TR/css-syntax-3/)
// section 3.3 replaces CR, CR LF and FF by LF before tokenization, and
// section 4.2 defines "newline" as U+000A only. glintfx reads the three
// in place (D-WP1-0121), so every observable result must equal the one
// the LF version gives. The inputs are built in memory from escapes
// ("\r", "\f"), never as fixture files: a file holding a real CR would be
// rewritten by autocrlf on Windows (GL-04).

namespace {

// The lexeme of a token must be a window of the caller's text, never a
// copy (D-WP1-0121: the sign points into the consumer's own bytes).
bool lexeme_is_window_of(std::string_view lexeme, std::string_view text) noexcept {
    if (lexeme.empty()) {
        return true;
    }
    const std::less_equal<const char *> at_or_before;
    return at_or_before(text.data(), lexeme.data()) &&
           at_or_before(lexeme.data() + lexeme.size(), text.data() + text.size());
}

// Every token of `tokens` points inside `text` (criterion 8 of the order).
bool every_lexeme_is_window_of(const std::vector<gltfx_gfss_token> &tokens,
                               std::string_view text) noexcept {
    for (const gltfx_gfss_token &token : tokens) {
        if (!lexeme_is_window_of(token.lexeme, text)) {
            return false;
        }
    }
    return true;
}

// Every LF of `lf_text` replaced by `newline`. The caller keeps the result
// alive for as long as any token points into it.
std::string with_line_break(std::string_view lf_text, std::string_view newline) {
    std::string text;
    for (const char ch : lf_text) {
        if (ch == '\n') {
            text += newline;
        } else {
            text += ch;
        }
    }
    return text;
}

// Same kind and, for every token that is not whitespace, the same line,
// column and lexeme text as the LF reference.
bool agrees_with_lf_reference(const gltfx_gfss_token &got,
                              const gltfx_gfss_token &reference) noexcept {
    if (got.kind != reference.kind) {
        return false;
    }
    if (got.kind == gltfx_gfss_token_kind::whitespace) {
        return true;
    }
    return got.line == reference.line && got.column == reference.column &&
           got.lexeme == reference.lexeme;
}

} // namespace

GLINTFX_TEST(gltfx_gfss_tokenize_reads_cr_ff_and_crlf_as_the_same_line_break_as_lf) {
    constexpr std::string_view k_lf_sheet = "a {\n  color: red;\n}\nb\n";
    struct line_break_variant {
        std::string_view name;
        std::string_view newline;
    };
    constexpr std::array<line_break_variant, 4> k_variants{{
        {"lf", "\n"},
        {"cr", "\r"},
        {"ff", "\f"},
        {"crlf", "\r\n"},
    }};
    const std::vector<gltfx_gfss_token> reference = gltfx_gfss_tokenize(k_lf_sheet).value();
    std::size_t variants_checked = 0;
    std::size_t tokens_checked = 0;
    for (const line_break_variant &variant : k_variants) {
        const std::string text = with_line_break(k_lf_sheet, variant.newline);
        const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(text).value();
        GLINTFX_CHECK_EQ(tokens.size(), reference.size());
        if (tokens.size() == reference.size()) {
            for (std::size_t index = 0; index < tokens.size(); ++index) {
                GLINTFX_CHECK(agrees_with_lf_reference(tokens[index], reference[index]));
                GLINTFX_CHECK(lexeme_is_window_of(tokens[index].lexeme, text));
                ++tokens_checked;
            }
        }
        ++variants_checked;
    }
    // GODS_LAWS.md GL-40: a zero count is a floor violation, never a pass.
    GLINTFX_CHECK_EQ(variants_checked, k_variants.size());
    std::println("gltfx_gfss_tokenize_reads_cr_ff_and_crlf_as_the_same_line_break_as_lf: {} "
                 "line-break variant(s), {} token(s) compared with the LF reference",
                 variants_checked, tokens_checked);
}

// "a" ident, "\r\n" whitespace, "b" ident, eof: four tokens, and "b" is on
// line 2 column 1. The trap: a CR and an LF each passed through
// advance_code_point() one at a time would count TWO lines here.
GLINTFX_TEST(gltfx_gfss_tokenize_counts_a_crlf_pair_as_one_line_break) {
    const std::string_view text = "a\r\nb";
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(text).value();
    GLINTFX_CHECK(every_lexeme_is_window_of(tokens, text));
    GLINTFX_CHECK_EQ(tokens.size(), static_cast<std::size_t>(4));
    if (tokens.size() == 4) {
        GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::whitespace);
        GLINTFX_CHECK(tokens[1].lexeme == std::string_view{"\r\n"});
        GLINTFX_CHECK_EQ(tokens[2].line, static_cast<std::uint32_t>(2));
        GLINTFX_CHECK_EQ(tokens[2].column, static_cast<std::uint32_t>(1));
    }
}

GLINTFX_TEST(gltfx_gfss_tokenize_counts_a_lone_cr_and_a_lone_ff_as_one_line_break_each) {
    constexpr std::array<std::string_view, 2> k_texts{{"a\rb", "a\fb"}};
    for (const std::string_view text : k_texts) {
        const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(text).value();
        GLINTFX_CHECK(every_lexeme_is_window_of(tokens, text));
        GLINTFX_CHECK_EQ(tokens.size(), static_cast<std::size_t>(4));
        if (tokens.size() == 4) {
            GLINTFX_CHECK_EQ(tokens[2].line, static_cast<std::uint32_t>(2));
            GLINTFX_CHECK_EQ(tokens[2].column, static_cast<std::uint32_t>(1));
        }
    }
}

// A CR or FF inside "..." ends the string as bad_string with the same
// closing_quote diagnostic as LF, without advancing past the break: the
// whitespace token that follows holds exactly the break's own bytes.
GLINTFX_TEST(gltfx_gfss_tokenize_cr_ff_or_crlf_inside_a_string_ends_it_as_bad_string) {
    struct broken_string {
        std::string_view text;
        std::string_view line_break;
    };
    constexpr std::array<broken_string, 3> k_broken_strings{{
        {"'ab\rcd'", "\r"},
        {"'ab\fcd'", "\f"},
        {"'ab\r\ncd'", "\r\n"},
    }};
    for (const broken_string &sample : k_broken_strings) {
        const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(sample.text).value();
        GLINTFX_CHECK(every_lexeme_is_window_of(tokens, sample.text));
        if (tokens.size() >= 2) {
            GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::bad_string);
            GLINTFX_CHECK(tokens[0].lexeme == std::string_view{"'ab"});
            GLINTFX_CHECK(tokens[0].diagnostic.expected == std::string_view{"closing_quote"});
            GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::whitespace);
            GLINTFX_CHECK(tokens[1].lexeme == sample.line_break);
            GLINTFX_CHECK_EQ(tokens[1].line, static_cast<std::uint32_t>(1));
            GLINTFX_CHECK_EQ(tokens[1].column, static_cast<std::uint32_t>(4));
        }
    }
}

// Backslash followed by CR, FF or CR LF inside a string is a line
// continuation: ONE string token, no diagnostic, and its lexeme covers
// every byte of the source, the CR LF pair included.
GLINTFX_TEST(gltfx_gfss_tokenize_backslash_then_cr_ff_or_crlf_inside_a_string_continues) {
    constexpr std::array<std::string_view, 3> k_texts{{
        "\"a\\\rb\"",
        "\"a\\\fb\"",
        "\"a\\\r\nb\"",
    }};
    for (const std::string_view text : k_texts) {
        const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(text).value();
        GLINTFX_CHECK(every_lexeme_is_window_of(tokens, text));
        GLINTFX_CHECK_EQ(tokens.size(), static_cast<std::size_t>(2));
        if (tokens.size() == 2) {
            GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::string);
            GLINTFX_CHECK(tokens[0].lexeme == text);
            GLINTFX_CHECK(tokens[0].diagnostic.expected.empty());
            GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::eof);
        }
    }
}

// Outside a string, backslash followed by CR, FF or CR LF is NOT a valid
// escape (section 4.3.8): the same delim-with-escape_sequence result the
// LF version gives today.
GLINTFX_TEST(gltfx_gfss_tokenize_backslash_before_cr_ff_or_crlf_is_not_an_escape) {
    constexpr std::array<std::string_view, 3> k_texts{{"\\\rb", "\\\fb", "\\\r\nb"}};
    for (const std::string_view text : k_texts) {
        const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(text).value();
        GLINTFX_CHECK(every_lexeme_is_window_of(tokens, text));
        if (!tokens.empty()) {
            GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::delim);
            GLINTFX_CHECK(tokens[0].lexeme == std::string_view{"\\"});
            GLINTFX_CHECK(tokens[0].diagnostic.expected == std::string_view{"escape_sequence"});
        }
    }
}

// "\41" then CR LF: the CR LF pair is the ONE optional whitespace after
// the hex digits (section 4.3.7 read with 3.3), so "b" keeps the same
// identifier (section 4.3.12's ident sequence). Result: one ident whose
// lexeme covers all six bytes, then eof on line 2 column 2. The LF
// version "\41\nb" gives the same kind sequence.
GLINTFX_TEST(gltfx_gfss_tokenize_hex_escape_takes_crlf_as_one_optional_space) {
    constexpr std::string_view k_crlf_text = "\\41\r\nb";
    const std::vector<gltfx_gfss_token> tokens = gltfx_gfss_tokenize(k_crlf_text).value();
    GLINTFX_CHECK(every_lexeme_is_window_of(tokens, k_crlf_text));
    GLINTFX_CHECK_EQ(tokens.size(), static_cast<std::size_t>(2));
    if (tokens.size() == 2) {
        GLINTFX_CHECK(tokens[0].kind == gltfx_gfss_token_kind::ident);
        GLINTFX_CHECK(tokens[0].lexeme == k_crlf_text);
        GLINTFX_CHECK(tokens[1].kind == gltfx_gfss_token_kind::eof);
        GLINTFX_CHECK_EQ(tokens[1].line, static_cast<std::uint32_t>(2));
        GLINTFX_CHECK_EQ(tokens[1].column, static_cast<std::uint32_t>(2));
    }

    const std::string lf_text = with_line_break(k_crlf_text, "\n");
    const std::vector<gltfx_gfss_token> lf_tokens = gltfx_gfss_tokenize(lf_text).value();
    GLINTFX_CHECK_EQ(lf_tokens.size(), tokens.size());
    if (lf_tokens.size() == tokens.size() && lf_tokens.size() == 2) {
        GLINTFX_CHECK(lf_tokens[0].kind == tokens[0].kind);
        GLINTFX_CHECK(lf_tokens[1].kind == tokens[1].kind);
        GLINTFX_CHECK_EQ(lf_tokens[1].line, tokens[1].line);
        GLINTFX_CHECK_EQ(lf_tokens[1].column, tokens[1].column);
    }
}
