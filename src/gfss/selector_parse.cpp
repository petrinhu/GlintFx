// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "selector_parse.hpp"

#include <new>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/gfss/tokenizer.hpp>

#include "tokenize_unbounded.hpp"

#include "anb_parse.hpp"
#include "diagnostic_vocabulary.hpp"
#include "escape_decode.hpp"
#include "selector_pseudo_vocabulary.hpp"

// selector_parse.cpp - GFSS-SEL-PARSE-CORE + GFSS-SEL-PARSE-PSEUDO-
// ELEMENT + GFSS-SEL-PARSE-ATTR (TODO.md, GODS_LAWS.md
// GL-17/GL-20/GL-27/GL-28/GL-40): the algorithm behind selector_parse.hpp's
// own parse_selector_list() - see that file's own header comment for
// the design tensions (result shape, noexcept) this implementation
// inherits rather than re-decides.
//
// GFSS-SEL-PARSE-ATTR'S OWN GRAMMAR, READ UNDER GODS_LAWS.md GL-29/GL-43
// (CSS2.1's own "attrib" production, since CSS Syntax Module Level 3's
// generic tokenizer has no dedicated ATTRIB_MATCHOP token of its own -
// this file's own match_attribute_operator() below explains why each
// operator is instead TWO byte-adjacent delim tokens): "[" S* IDENT S*
// [ ATTRIB_MATCHOP S* [ IDENT | STRING ] S* ]? "]" - whitespace (S*)
// permitted around every part, an operator+value pair entirely OPTIONAL
// (the bare presence form). parse_attribute_selector() below is a
// FIXED, bounded sequence of at most five tokens (name, operator
// prefix, operator suffix, value, close bracket) with NO loop over
// content and NO recursion - unlike capture_functional_argument()'s own
// anti-DoS concern below, an attribute value is a single ident-or-
// string token by this grammar, never a nested sub-selector, so there
// is no unbounded-depth hazard to guard against here at all.
//
// LAYERED ON TOP OF GFSS-TOKEN's OWN TOKEN STREAM, NEVER RE-SCANNING
// BYTES ITSELF (the SAME relationship color_parse.cpp's own header
// comment already documents for GFSS-COLOR-PARSE): every helper below
// walks a flat std::vector<gltfx_gfss_token> that
// tokenizer.hpp's own gltfx_gfss_tokenize() built once, in
// parse_selector_list() itself - comments are already gone (silently
// skipped by the tokenizer, tokenizer.hpp's own contract) and every
// token's `lexeme` is still a view into the CALLER's own `text` buffer
// (tokenizer.hpp's own gltfx_gfss_cursor::source comment), which is
// exactly what lets capture_functional_argument() below compute a raw
// argument span by POINTER ARITHMETIC on two tokens' own lexemes,
// never by re-reading `text` a second time.
//
// ADJACENCY IS BYTE-POINTER EQUALITY, NOT "NO WHITESPACE TOKEN IN
// BETWEEN" (scope decision made HERE, GODS_LAWS.md GL-27, marked
// INFERENCE): CSS Selectors Level 4's own grammar requires a class
// selector's '.' and a pseudo-class's ':' to be immediately followed
// by their identifier, with NOTHING between them - not even a comment.
// tokens_are_adjacent() below checks
// `first.lexeme.data() + first.lexeme.size() == second.lexeme.data()`,
// which is stricter than "no whitespace TOKEN separates them": a
// comment between the two (silently deleted by the tokenizer, so it
// never becomes a token of its own) still leaves a BYTE GAP between
// the two lexemes, which this check correctly rejects - the SAME
// "comments behave like whitespace" reading token.hpp's own header
// comment already establishes for this track's grammar.
//
// PAREN DEPTH IS COUNTED ON THE TOKEN STREAM, NEVER BY RECURSING INTO
// THE ARGUMENT (GODS_LAWS.md GL-40's own "anti-DoS de folha hostil"
// concern, named explicitly for GFSS-SEL-PARSE-NOT's future recursive
// parse - TODO.md): capture_functional_argument() below is an
// ITERATIVE loop over the flat token vector, tracking depth with a
// plain `int`. A functional pseudo-class's own '(' is not a separate
// open_paren TOKEN (tokenizer.hpp's own consume_ident_like_token()
// consumes it as the LAST byte of the function-token's own lexeme,
// e.g. "nth-child("), so a NESTED function token (":not(:nth-child(2))"
// has one) must count as an opening paren too, exactly like a bare
// open_paren token - paren_depth_delta() below treats both the same
// way. Because this loop never calls itself, an arbitrarily deep chain
// of nested parentheses inside a raw argument costs stack space
// proportional to ZERO, only the token vector's own O(n) memory - this
// fatia's own service order names "aninhamento profundo" as a hostile
// case to prove exactly this.
//
// EVERY HELPER BELOW RETURNS A SMALL "ok/value/diagnostic" STRUCT, THE
// SAME SHAPE color_parse_result (color_parse.hpp) ALREADY ESTABLISHES
// for this track - never a bool-plus-out-param, and never throwing a
// glintfx-defined exception across an internal call (this file has no
// public boundary of its own to guard - GODS_LAWS.md GL-22 governs the
// PUBLIC surface, not a private helper's own return shape).
//
// GFSS-SEL-PARSE-NOT (TODO.md, 05/09/2026, GODS_LAWS.md GL-17/GL-20/GL-40):
// `:not(s1, s2, ...)` takes a LIST of COMPLEX selectors, verified
// against the format's own doc example ("div:not(:nth-child(2),
// p > *)") - not a forgiving-parse "skip what fails" list (CSS
// Selectors Level 4's own `:not()` uses a plain, non-forgiving
// <complex-selector-list>, unlike `:is()`/`:where()`'s own FORGIVING
// list - read under GODS_LAWS.md GL-29), so ONE malformed selector inside
// `:not()`'s own argument fails the WHOLE selector, the SAME "fail
// closed, never half-accept" posture this file's own top-level
// parse_selector_list_impl() already has for the outer list. The
// argument is RECURSION on THIS SAME parser (parse_not_argument() below
// calls parse_selector_list_impl() again, on the raw bytes selector_
// ast.hpp's own gfss_simple_selector::raw_argument already captured for
// every functional pseudo-class) - `context` (parse_context: the `:not()`
// nesting count and the declared combinator bound) is threaded through
// every helper on this call path (parse_one_simple_selector/
// parse_pseudo_selector/parse_functional_pseudo/parse_compound_selector/
// parse_complex_selector/parse_selector_list_impl itself) as a single
// const reference, never a mutable global or a thread_local counter -
// ONE owner (parse_selector_list_impl's own caller, either the public
// parse_selector_list() at depth 0 or attach_not_argument() one level
// deeper) means there is no second place a count could be incremented
// and silently disagree with this one. k_max_not_nesting_depth below is
// this fatia's own anti-DoS bound on how many `:not()` may nest inside
// one another - see its own comment for why 10, not a rounder-looking
// number.

namespace glintfx::style::detail {

namespace {

// Read-only view of the token list gltfx_gfss_tokenize() returned: passed by
// value, and valid only while that list is alive (the caller keeps it).
using token_span = std::span<const gltfx_gfss_token>;

// What every call of the recursive core carries down: how many `:not()`
// this call is already inside (the anti-DoS bound, k_max_not_nesting_depth)
// and the declared combinator bound (CADEIA-DE-COMBINADORES-SEM-TETO). One
// value, passed by const reference, so no helper needs a fifth parameter
// (GL-17: at most four). Both fields are read-only inside a call; only
// parse_not_argument() makes a nested context, with one more `:not()`.
struct parse_context {
    int not_depth = 0;
    selector_parse_limits limits{};
};

// Forward-declared here, DEFINED near the bottom of this anonymous
// namespace (right after parse_complex_selector(), which it calls) - a
// genuine forward reference, not a stylistic choice: parse_not_argument()
// below is needed by parse_functional_pseudo(), which this file's own
// top-to-bottom order defines BEFORE parse_complex_selector() exists yet
// (GFSS-SEL-PARSE-NOT's own recursion, TODO.md, 05/09/2026 - this file's
// own top comment above explains why `depth` is a plain threaded
// parameter, never a global).
[[nodiscard]] selector_parse_result parse_selector_list_impl(std::string_view text,
                                                             const parse_context &context);

[[nodiscard]] gltfx_gfss_diagnostic make_diagnostic(const gltfx_gfss_token &at,
                                                    std::string_view expected) noexcept {
    return gltfx_gfss_diagnostic{
        .line = at.line, .column = at.column, .expected = expected, .detail = {}};
}

// See this file's own header comment above on why byte-pointer
// equality, not "no whitespace token between them", is the correct
// adjacency test for this grammar.
[[nodiscard]] bool tokens_are_adjacent(const gltfx_gfss_token &first,
                                       const gltfx_gfss_token &second) noexcept {
    return first.lexeme.data() + first.lexeme.size() == second.lexeme.data();
}

// A function-token's own lexeme always ends with the '(' that started
// it (tokenizer.hpp's own consume_ident_like_token()/consume_url_or_
// function_token()) - this strips exactly that one trailing byte to
// recover the bare function NAME, e.g. "nth-child(" -> "nth-child".
[[nodiscard]] std::string_view function_name(std::string_view lexeme) noexcept {
    return lexeme.substr(0, lexeme.size() - 1);
}

// D-WP1-0122: every name the matcher reads is the DECODED text, owned.
// One helper per escape_mode so each call site states which production
// it is in; the decoder itself never sees a selector-level decision.
[[nodiscard]] std::string identifier_text(std::string_view lexeme) {
    return decode_css_escapes(lexeme, escape_mode::identifier);
}

// +1 for a token that OPENS a nesting level this scanner must later
// close (a bare '(' or a nested function-token, which carries its own
// '(' as the LAST byte of its lexeme - see this file's own header
// comment above), -1 for the ')' that closes one, 0 for anything else.
// Never recurses - see this file's own header comment above on why
// this predicate is the anti-DoS mechanism, not a depth limit.
[[nodiscard]] int paren_depth_delta(gltfx_gfss_token_kind kind) noexcept {
    if (kind == gltfx_gfss_token_kind::open_paren || kind == gltfx_gfss_token_kind::function) {
        return 1;
    }
    if (kind == gltfx_gfss_token_kind::close_paren) {
        return -1;
    }
    return 0;
}

// Advances `index` past every consecutive whitespace token starting
// there, returning whether at least one was skipped - the caller uses
// that to distinguish "there was a gap here" (a candidate descendant
// combinator) from "these two tokens are already touching".
bool skip_whitespace(const token_span tokens, std::size_t &index) noexcept {
    bool skipped = false;
    while (tokens[index].kind == gltfx_gfss_token_kind::whitespace) {
        ++index;
        skipped = true;
    }
    return skipped;
}

// The delim token matching `child`/`next_sibling`/`subsequent_sibling`
// in selector_ast.hpp's own gfss_combinator_table, or std::nullopt for
// anything else (including `descendant`'s own table row, which never
// matches: no delim token's lexeme is ever a literal space - see that
// table's own header comment). A single lookup here replaces what
// would otherwise be a hand-written if/else chain that could drift
// from the enum selector_ast.hpp itself defines.
[[nodiscard]] std::optional<gfss_combinator>
explicit_combinator_from(const gltfx_gfss_token &tok) noexcept {
    if (tok.kind != gltfx_gfss_token_kind::delim || tok.lexeme.size() != 1) {
        return std::nullopt;
    }
    for (const auto &entry : gfss_combinator_table) {
        if (entry.combinator != gfss_combinator::descendant &&
            entry.delimiter == tok.lexeme.front()) {
            return entry.combinator;
        }
    }
    return std::nullopt;
}

struct argument_capture_outcome {
    bool ok = false;
    std::string_view text;
    std::size_t next_index = 0;
    gltfx_gfss_diagnostic diagnostic{};
};

// Captures the RAW bytes of a functional pseudo-class's own argument -
// everything between its '(' (already consumed as part of
// `function_token`'s own lexeme) and the matching ')' - without
// analyzing a single byte of it (this fatia's own scope line: "guarda
// o argumento cru"). `start_index` is the token right after
// `function_token` in the stream. See this file's own header comment
// above for why this is a flat loop, never recursion.
[[nodiscard]] argument_capture_outcome
capture_functional_argument(const token_span tokens, std::size_t start_index,
                            const gltfx_gfss_token &function_token) noexcept {
    const char *begin = function_token.lexeme.data() + function_token.lexeme.size();
    int depth = 1;
    for (std::size_t idx = start_index; idx < tokens.size(); ++idx) {
        const gltfx_gfss_token &tok = tokens[idx];
        if (tok.kind == gltfx_gfss_token_kind::eof) {
            break;
        }
        depth += paren_depth_delta(tok.kind);
        if (depth == 0) {
            const char *end = tok.lexeme.data();
            return {.ok = true,
                    .text = std::string_view(begin, static_cast<std::size_t>(end - begin)),
                    .next_index = idx + 1,
                    .diagnostic = {}};
        }
    }
    return {.ok = false,
            .text = {},
            .next_index = 0,
            .diagnostic = make_diagnostic(function_token, k_expected_closing_parenthesis)};
}

struct simple_selector_outcome {
    bool ok = false;
    gfss_simple_selector selector{};
    gltfx_gfss_diagnostic diagnostic{};
};

// GFSS-SEL-PARSE-PSEUDO-ELEMENT (TODO.md, 05/09/2026, GODS_LAWS.md
// GL-28 decision 11 of 26/08/2026): true iff `tokens[index]` is a ':'
// immediately followed, with NO gap, by a SECOND ':' - CSS Selectors
// Level 4's own "::" pseudo-element sigil is two adjacent colon
// TOKENS, never one (GFSS-TOKEN's own tokenizer.cpp has no "::" token
// kind of its own - token.hpp's own GLINTFX_GFSS_TOKEN_KIND_LIST names
// 25 classes, `colon` among them, singular). Byte-pointer adjacency,
// the SAME test tokens_are_adjacent() already is, so a comment between
// the two colons (silently deleted by the tokenizer, never becoming a
// token) still correctly fails this check.
[[nodiscard]] bool starts_pseudo_element(const token_span tokens, std::size_t index) noexcept {
    const std::size_t second_index = index + 1;
    return second_index < tokens.size() &&
           tokens[second_index].kind == gltfx_gfss_token_kind::colon &&
           tokens_are_adjacent(tokens[index], tokens[second_index]);
}

// `tokens[index]` is the FIRST ':' of a "::" pseudo-element - the
// caller (parse_one_simple_selector below) already confirmed, via
// starts_pseudo_element() above, that a second, adjacent ':' follows.
// Requires an ident IMMEDIATELY adjacent to that SECOND colon (the
// SAME adjacency rule parse_pseudo_selector() already applies to the
// single-colon forms), matching one of the two known pseudo-element
// names (selector_pseudo_vocabulary.hpp's own k_pseudo_element_names).
// NEVER the single-colon legacy CSS2.1 spelling (":before") - that
// text takes the OTHER branch of parse_one_simple_selector's own
// dispatch below, unchanged by this addition, and still fails there as
// an unknown simple pseudo-class (gfss_selector_parse_test.cpp's own
// regression proof). OUT OF SCOPE, ON PURPOSE (this fatia's own
// service order, and selector_ast.hpp's own header comment above):
// fabricating the box a pseudo-element denotes is LAYOUT-PSEUDO-BOXES'
// job, not this one's - this function only recognizes the GRAMMAR and
// records the bare name, the same "shape, not meaning" scope
// parse_pseudo_selector() already keeps for `pseudo_class`. Advances
// `index` past the whole "::name" on success.
[[nodiscard]] simple_selector_outcome parse_pseudo_element(const token_span tokens,
                                                           std::size_t &index) {
    const gltfx_gfss_token &second_colon = tokens[index + 1];
    const std::size_t name_index = index + 2;
    const bool has_adjacent_ident = name_index < tokens.size() &&
                                    tokens[name_index].kind == gltfx_gfss_token_kind::ident &&
                                    tokens_are_adjacent(second_colon, tokens[name_index]);
    if (!has_adjacent_ident) {
        return {.ok = false,
                .selector = {},
                .diagnostic =
                    make_diagnostic(second_colon, k_expected_identifier_after_double_colon)};
    }
    const gltfx_gfss_token &name = tokens[name_index];
    std::string decoded = identifier_text(name.lexeme);
    if (!is_known_pseudo_element(decoded)) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(name, k_expected_known_pseudo_element)};
    }
    index = name_index + 1;
    return {.ok = true,
            .selector = gfss_simple_selector{.kind = gfss_simple_selector_kind::pseudo_element,
                                             .name = std::move(decoded),
                                             .raw_argument = {},
                                             .attribute_value = {},
                                             .not_selectors = {}},
            .diagnostic = {}};
}

// `tokens[index]` is a '.' delim; a class selector requires an ident
// token IMMEDIATELY adjacent to it (see this file's own header comment
// above on adjacency). Advances `index` past both tokens on success.
[[nodiscard]] simple_selector_outcome parse_class_selector(const token_span tokens,
                                                           std::size_t &index) {
    const gltfx_gfss_token &dot = tokens[index];
    const std::size_t name_index = index + 1;
    const bool has_adjacent_ident = name_index < tokens.size() &&
                                    tokens[name_index].kind == gltfx_gfss_token_kind::ident &&
                                    tokens_are_adjacent(dot, tokens[name_index]);
    if (!has_adjacent_ident) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(dot, k_expected_identifier_after_dot)};
    }
    index = name_index + 1;
    return {.ok = true,
            .selector = gfss_simple_selector{.kind = gfss_simple_selector_kind::class_selector,
                                             .name = identifier_text(tokens[name_index].lexeme),
                                             .raw_argument = {},
                                             .attribute_value = {},
                                             .not_selectors = {}},
            .diagnostic = {}};
}

// GFSS-SEL-PARSE-NOT's OWN ANTI-DOS DEPTH LIMIT (TODO.md, 05/09/2026,
// this fatia's own service order: "limite de profundidade com
// diagnostico"). UNLIKE capture_functional_argument()'s own paren-depth
// counter above (an ITERATIVE loop that costs zero stack no matter how
// deep a raw argument's own parentheses nest), parsing `:not()`'s own
// ARGUMENT is REAL C++ call-stack recursion: attach_not_argument() below
// calls parse_not_argument(), which calls straight back into this file's
// own parse_selector_list_impl() - which can itself contain another
// `:not()` whose own argument calls back in again. A hostile leaf's own
// `:not(:not(:not(...)))` chain, arbitrarily deep, would otherwise grow
// the real C++ stack by roughly SIX frames per nesting level
// (parse_selector_list_impl -> parse_complex_selector ->
// parse_compound_selector -> parse_one_simple_selector ->
// parse_pseudo_selector -> parse_functional_pseudo -> attach_not_
// argument -> parse_not_argument, back to the first), eventually
// overflowing it - exactly the "folha hostil" this fatia's own service
// order names by name (base de consumidores aberta e desconhecida,
// GODS_LAWS.md LEI ZERO: this library never trusts a stylesheet's own
// author to be well-behaved).
//
// 10, NOT A ROUNDER-LOOKING NUMBER (this fatia's own service order's own
// warning, echoing a REAL measured defect this project already hit once
// - GATE-LLROUND-ORDER, TODO.md, 28/08/2026, where a margin picked too
// generously let a genuine defect slip past every test): no real
// stylesheet, hand-written or generated, plausibly nests `:not()` inside
// `:not()` more than a handful of levels - CSS Selectors Level 4's own
// worked examples never go past ONE. A bound an order of magnitude past
// that is comfortably past every LEGITIMATE use this library's own open,
// unknown consumer base could have (GODS_LAWS.md LEI ZERO), while still
// tripping far before the real recursion above could threaten an actual
// call stack (10 levels * ~6 frames each is a few dozen frames, a small
// fraction of any thread's own stack budget). Chosen DELIBERATELY MODEST
// - the accident this limit is FIRST for is a person or a generator
// nesting `:not()` by mistake far past anything legible, not only the
// leaf trying to hurt the process; a limit so large it only ever fires
// against active hostility would leave that first, more common case
// with no diagnostic at all until the stack itself gave out.
constexpr int k_max_not_nesting_depth = 10;

struct not_argument_outcome {
    bool ok = false;
    std::vector<gfss_complex_selector> selectors;
    gltfx_gfss_diagnostic diagnostic{};
};

// `:not()`'s own argument is a comma-separated list of COMPLEX selectors
// - the EXACT same shape parse_selector_list_impl() already produces for
// the OUTER selector list (this file's own top comment above), so this
// is that SAME parser, called again on `raw_argument`'s own raw bytes.
// `depth` is the CURRENT nesting level (the caller, attach_not_argument()
// below, already checked it against k_max_not_nesting_depth before
// calling this) - `depth + 1` is threaded to the recursive call, so one
// level of `:not()` nesting is counted as exactly one step, never zero
// (which would let an unbounded chain hide behind a single level's own
// budget) and never two (double-counting the same step).
// NOEXCEPT-ALLOC-B8 fatia F5 (/var/tmp/glintfx-plan/plano-conserto-
// noexcept.md sec. "F5", GODS_LAWS.md GL-20/GL-22, ESCOPO.md Decisao 8):
// NOT noexcept anymore - the recursive parse_selector_list_impl() call
// below allocates (its own tokenize() call, and every push_back() down
// its own call tree), and this function's own caller chain up through
// attach_not_argument()/parse_functional_pseudo()/parse_pseudo_
// selector()/parse_one_simple_selector() is ALSO stripped of noexcept
// by this SAME fatia, right below - removing noexcept from only THIS
// function, alone, would still terminate the process the moment the
// exception tried to cross attach_not_argument()'s own boundary one
// frame up (measured, not assumed: gfss_selector_parse_oom_test.cpp's
// own header comment documents the exact N that proved this the hard
// way before this comment existed).
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
[[nodiscard]] not_argument_outcome parse_not_argument(std::string_view raw_argument,
                                                      const parse_context &context) {
    // NOT `const` (GODS_LAWS.md L-17's own "o gemeo" caught this once
    // already in this fatia, by performance-move-const-arg, before this
    // comment existed): a `const selector_parse_result` here would make
    // `std::move(nested.value.selectors)` below silently degrade into a
    // COPY of the whole nested vector-of-vectors, the exact allocation
    // this move exists to avoid.
    const parse_context nested_context{.not_depth = context.not_depth + 1,
                                       .limits = context.limits};
    selector_parse_result nested = parse_selector_list_impl(raw_argument, nested_context);
    if (!nested.ok) {
        // Propagates the NESTED diagnostic UNCHANGED - the SAME
        // "propagate upward, never re-diagnose" layering this file's own
        // header comment already applies to a bad string used as an
        // attribute value. Its own line/column already point INSIDE
        // `raw_argument`'s own bytes (gltfx_gfss_tokenize() re-numbers
        // line/column from 1 for whatever buffer it is given, so a
        // syntax error found here is counted from the START of the
        // argument, never from the outer document) - exactly what this
        // fatia's own service order asks for ("a coluna tem que apontar
        // dentro do argumento, nao no :not de fora"), never the position
        // of the `:not(` token that opened it.
        return {.ok = false, .selectors = {}, .diagnostic = nested.diagnostic};
    }
    return {.ok = true, .selectors = std::move(nested.value.selectors), .diagnostic = {}};
}

// Only `:not()` reaches this - the caller (parse_functional_pseudo below)
// checks `name == "not"` before calling. `function_token` is `:not(`
// itself: the depth-limit diagnostic points THERE (not inside the
// argument) because nothing inside has been analyzed yet at the point
// this bound trips - this is a decision about how deep the CALLER may
// nest, made before recursing, so the most specific true statement is
// "this `:not(` is one nesting level too many", not a byte position that
// was never reached.
// NOEXCEPT-ALLOC-B8 fatia F5, EXTENSAO AUTORIZADA PELO LIDER (18/09/2026,
// GODS_LAWS.md GL-20/GL-22, ESCOPO.md Decisao 8): NOT noexcept anymore -
// this function sits directly between parse_not_argument() (fixed by
// this SAME fatia, below) and its own caller, parse_functional_pseudo()
// (also fixed right below) - measured, not assumed (gfss_selector_
// parse_oom_test.cpp's own header comment documents the exact N that
// proved, before this edit, that fixing parse_not_argument() ALONE was
// not enough: the exception hit THIS function's own noexcept boundary
// one frame up and terminated the process anyway).
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
[[nodiscard]] simple_selector_outcome attach_not_argument(gfss_simple_selector selector,
                                                          const gltfx_gfss_token &function_token,
                                                          const parse_context &context) {
    if (context.not_depth >= k_max_not_nesting_depth) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(function_token, k_expected_not_recursion_limit)};
    }
    // NOT `const` - same reason as parse_not_argument()'s own `nested`
    // local just above: `std::move(argument.selectors)` below needs a
    // non-const source or it silently falls back to a copy.
    not_argument_outcome argument = parse_not_argument(selector.raw_argument, context);
    if (!argument.ok) {
        return {.ok = false, .selector = {}, .diagnostic = argument.diagnostic};
    }
    selector.not_selectors = std::move(argument.selectors);
    return {.ok = true, .selector = std::move(selector), .diagnostic = {}};
}

// GFSS-SEL-PARSE-NTH's OWN VALIDATION, WIRED IN HERE (TODO.md,
// reopened 05/09/2026 - GODS_LAWS.md GL-20/GL-40, a defect found by
// measurement: `:nth-child(banana)`, `:nth-child()` and `:nth-child(n+)`
// were all ACCEPTED at this layer before this fatia, with the argument
// left raw and unread - selector_pseudo_vocabulary.hpp's own five
// functional names include four (nth-child, nth-last-child, nth-of-
// type, nth-last-of-type) whose argument grammar is An+B, and a leaf
// author who misspells that argument got a rule that silently NEVER
// MATCHES, with no diagnostic anywhere - exactly the "aceitar e nunca
// casar e falha silenciosa" shape the project leader already refused
// once for an unrelated contract (ESCOPO.md, 02/09/2026 decision 1),
// verbatim: "falhar onde alguem ve vale mais que funcionar pela metade
// em silencio". Applying that same, already-made decision here, not a
// new one.
//
// SAME SHAPE AS attach_not_argument() ABOVE, ON PURPOSE: propagates the
// NESTED diagnostic UNCHANGED (parse_anb()'s own anb_parse_result::
// diagnostic already has line/column counted from the START of
// `raw_argument`'s own bytes, the SAME "points inside the argument, not
// at the outer `:name(` token" convention parse_not_argument()'s own
// comment documents above - anb_parse.cpp re-tokenizes `text` with this
// SAME track's own gltfx_gfss_tokenize(), which re-numbers line/column
// from 1 for whatever buffer it is given).
[[nodiscard]] simple_selector_outcome attach_anb_validation(gfss_simple_selector selector) {
    const anb_parse_result argument = parse_anb(selector.raw_argument);
    if (!argument.ok) {
        return {.ok = false, .selector = {}, .diagnostic = argument.diagnostic};
    }
    // The PARSED gfss_anb itself is deliberately NOT stored anywhere in
    // `selector` - only its VALIDITY is used here. anb_parse.hpp's own
    // header comment still calls this "a standalone utility, never
    // wired into the selector AST": GFSS-MATCH-STRUCT (src/gfui/
    // structural_match.cpp) re-parses the SAME raw_argument at match
    // time, now knowing (by this validation having already passed) that
    // the re-parse can never fail - see that file's own header comment
    // for the internal-defect assert() this validation makes possible.
    return {.ok = true, .selector = std::move(selector), .diagnostic = {}};
}

// `tokens[function_index]` is a function-token whose name is already
// known to be one of the five recognized functional pseudo-classes
// (the caller checks that before calling this). Captures the raw
// argument and advances `index` past the whole `:name(...)` on
// success. `depth` is only READ by "not" (attach_not_argument() above) -
// every other functional pseudo-class's own argument (An+B, GFSS-SEL-
// PARSE-NTH) has no recursion of its own, so `depth` passes through
// untouched for them.
// NOEXCEPT-ALLOC-B8 fatia F5, EXTENSAO AUTORIZADA PELO LIDER (18/09/2026):
// NOT noexcept anymore - same chain-link reasoning as attach_not_
// argument() above, one level further out (this function calls it).
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
[[nodiscard]] simple_selector_outcome parse_functional_pseudo(const token_span tokens,
                                                              std::size_t function_index,
                                                              std::size_t &index,
                                                              const parse_context &context) {
    const gltfx_gfss_token &function_token = tokens[function_index];
    const std::string name = identifier_text(function_name(function_token.lexeme));
    const auto argument = capture_functional_argument(tokens, function_index + 1, function_token);
    if (!argument.ok) {
        return {.ok = false, .selector = {}, .diagnostic = argument.diagnostic};
    }
    index = argument.next_index;
    gfss_simple_selector selector{.kind = gfss_simple_selector_kind::pseudo_function,
                                  .name = name,
                                  .raw_argument = argument.text,
                                  .attribute_value = {},
                                  .not_selectors = {}};
    if (name == "not") {
        return attach_not_argument(std::move(selector), function_token, context);
    }
    // Every OTHER functional pseudo-class name reaching here is one of
    // the four An+B ones (selector_pseudo_vocabulary.hpp's own closed
    // list has exactly five functional names, and "not" is handled
    // above) - validated by attach_anb_validation() above.
    return attach_anb_validation(std::move(selector));
}

// The ident that follows a ':' (at `next_index`) names a simple pseudo-class.
// It is rejected when it is outside the vocabulary, and also when the
// eight-fact node contract can never answer it (GFSS-SEL-REJECT-ORPHAN,
// TODO.md 22/09/2026). On success `index` moves past the name.
[[nodiscard]] simple_selector_outcome
parse_simple_pseudo_class(const token_span tokens, std::size_t next_index, std::size_t &index) {
    const gltfx_gfss_token &next = tokens[next_index];
    std::string decoded = identifier_text(next.lexeme);
    if (!is_known_simple_pseudo(decoded)) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(next, k_expected_known_pseudo_class)};
    }
    // Checked AFTER, never instead of, is_known_simple_pseudo() above: a genuinely
    // unknown name still gets k_expected_known_pseudo_class, never this one. The
    // list of orphans is selector_pseudo_vocabulary.hpp's GLINTFX_GFSS_ORPHAN_
    // SIMPLE_PSEUDO_LIST (ESCOPO.md, "Recusar na leitura da folha").
    if (is_orphan_simple_pseudo(decoded)) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(next, k_expected_answerable_pseudo_class)};
    }
    index = next_index + 1;
    return {.ok = true,
            .selector = gfss_simple_selector{.kind = gfss_simple_selector_kind::pseudo_class,
                                             .name = std::move(decoded),
                                             .raw_argument = {},
                                             .attribute_value = {},
                                             .not_selectors = {}},
            .diagnostic = {}};
}

// `tokens[index]` is a ':' delim; a pseudo-class requires an ident (no
// argument) or a function-token (functional pseudo) IMMEDIATELY
// adjacent to it. Advances `index` past the whole pseudo-class on
// success.
// NOEXCEPT-ALLOC-B8 fatia F5, EXTENSAO AUTORIZADA PELO LIDER (18/09/2026):
// NOT noexcept anymore - same chain-link reasoning as attach_not_
// argument()/parse_functional_pseudo() above, one level further out.
[[nodiscard]] simple_selector_outcome
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
parse_pseudo_selector(const token_span tokens, std::size_t &index, const parse_context &context) {
    const gltfx_gfss_token &colon = tokens[index];
    const std::size_t next_index = index + 1;
    if (next_index >= tokens.size() || !tokens_are_adjacent(colon, tokens[next_index])) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(colon, k_expected_identifier_after_colon)};
    }
    const gltfx_gfss_token &next = tokens[next_index];
    if (next.kind == gltfx_gfss_token_kind::ident) {
        return parse_simple_pseudo_class(tokens, next_index, index);
    }
    if (next.kind == gltfx_gfss_token_kind::function) {
        if (!is_known_functional_pseudo(identifier_text(function_name(next.lexeme)))) {
            return {.ok = false,
                    .selector = {},
                    .diagnostic = make_diagnostic(next, k_expected_known_pseudo_function)};
        }
        return parse_functional_pseudo(tokens, next_index, index, context);
    }
    return {.ok = false,
            .selector = {},
            .diagnostic = make_diagnostic(colon, k_expected_identifier_after_colon)};
}

struct attribute_operator_outcome {
    bool matched = false;
    gfss_attribute_operator op = gfss_attribute_operator::equals;
    std::size_t next_index = 0;
};

// `tokens[index]` is the first token right after an attribute name and
// any whitespace. Recognizes one of the six operator spellings
// selector_ast.hpp's own gfss_attribute_operator_table lists, by table
// lookup - never a hand-written if/else chain that could drift from
// that table (the SAME technique explicit_combinator_from() above uses
// for the four combinators). `matched` is false, not a diagnosed
// error, when nothing here looks like an operator start at all: this
// function alone cannot tell a legitimately absent operator (the
// caller has already ruled out the presence form's own "]" before
// calling this) from a genuinely invented one (e.g. "%=") - that
// distinction is the CALLER's job (parse_attribute_selector below),
// since only it knows this is the "operator or close" grammar
// position.
[[nodiscard]] attribute_operator_outcome match_attribute_operator(const token_span tokens,
                                                                  std::size_t index) noexcept {
    const gltfx_gfss_token &tok = tokens[index];
    if (tok.kind == gltfx_gfss_token_kind::delim && tok.lexeme == std::string_view{"="}) {
        return {.matched = true, .op = gfss_attribute_operator::equals, .next_index = index + 1};
    }
    if (tok.kind != gltfx_gfss_token_kind::delim || tok.lexeme.size() != 1) {
        return {.matched = false, .op = {}, .next_index = index};
    }
    const std::size_t equals_index = index + 1;
    const bool has_adjacent_equals = equals_index < tokens.size() &&
                                     tokens[equals_index].kind == gltfx_gfss_token_kind::delim &&
                                     tokens[equals_index].lexeme == std::string_view{"="} &&
                                     tokens_are_adjacent(tok, tokens[equals_index]);
    if (!has_adjacent_equals) {
        return {.matched = false, .op = {}, .next_index = index};
    }
    for (const auto &entry : gfss_attribute_operator_table) {
        if (entry.prefix == tok.lexeme.front()) {
            return {.matched = true, .op = entry.op, .next_index = equals_index + 1};
        }
    }
    return {.matched = false, .op = {}, .next_index = index};
}

struct attribute_value_outcome {
    bool ok = false;
    // RAW text (D-WP1-0122, option 6 approved by the coordinator): the decode
    // happens where the selector is built, in parse_attribute_comparison(),
    // so this struct never owns a string and needs no allocation.
    std::string_view text;
    escape_mode mode = escape_mode::identifier;
    std::size_t next_index = 0;
    gltfx_gfss_diagnostic diagnostic{};
};

// `tokens[index]` is the first token right after an attribute operator.
// Reads the value grammar this fatia's own service order registers as
// a default "para veto" (CSS's own convention, since gfss's own format
// documentation does not specify quoting here at all): an <ident-token>
// decodes to its own lexeme verbatim (the SAME "lexeme is the raw
// source span" rule every other ident-shaped simple selector already
// follows), a <string-token> strips EXACTLY its own one opening and one
// closing quote character (never resolving an escape inside it -
// selector_ast.hpp's own header comment on gfss_simple_selector::
// attribute_value explains why). A <bad-string-token>, or a
// <string-token> that already carries its OWN diagnostic (the
// EOF-without-closing-quote case tokenizer.cpp's own
// consume_string_token() leaves as kind::string, not kind::bad_string -
// that function's own header comment), PROPAGATES that token's own
// diagnostic upward unchanged - the SAME layering color_parse.cpp's own
// parse_color() already applies to bad_string/bad_url, reused here
// rather than re-invented, so "aspas nao fechadas" reports the
// tokenizer's own k_expected_closing_quote, never a selector-parser
// diagnostic pretending to know more than the lexical layer already
// determined.
[[nodiscard]] attribute_value_outcome parse_attribute_value(const token_span tokens,
                                                            std::size_t index) noexcept {
    const gltfx_gfss_token &tok = tokens[index];
    if (tok.kind == gltfx_gfss_token_kind::ident) {
        return {.ok = true,
                .text = tok.lexeme,
                .mode = escape_mode::identifier,
                .next_index = index + 1,
                .diagnostic = {}};
    }
    if (tok.kind == gltfx_gfss_token_kind::bad_string || !tok.diagnostic.expected.empty()) {
        return {.ok = false, .text = {}, .next_index = 0, .diagnostic = tok.diagnostic};
    }
    if (tok.kind == gltfx_gfss_token_kind::string) {
        return {.ok = true,
                .text = tok.lexeme.substr(1, tok.lexeme.size() - 2),
                .mode = escape_mode::string,
                .next_index = index + 1,
                .diagnostic = {}};
    }
    return {.ok = false,
            .text = {},
            .next_index = 0,
            .diagnostic = make_diagnostic(tok, k_expected_attribute_value)};
}

// What follows the name of "[name ...]" when an operator is present: the operator,
// the value and the closing ']'. In: `cursor` is the token after the name. Out, on
// success: `cursor` is past the ']'. `open_bracket` anchors the missing-']' diagnostic.
[[nodiscard]] simple_selector_outcome
parse_attribute_comparison(const token_span tokens, std::size_t &cursor,
                           const gltfx_gfss_token &name, const gltfx_gfss_token &open_bracket) {
    const attribute_operator_outcome op = match_attribute_operator(tokens, cursor);
    if (!op.matched) {
        return {.ok = false,
                .selector = {},
                .diagnostic =
                    make_diagnostic(tokens[cursor], k_expected_attribute_operator_or_close)};
    }
    cursor = op.next_index;
    skip_whitespace(tokens, cursor);

    const attribute_value_outcome value = parse_attribute_value(tokens, cursor);
    if (!value.ok) {
        return {.ok = false, .selector = {}, .diagnostic = value.diagnostic};
    }
    cursor = value.next_index;
    skip_whitespace(tokens, cursor);

    if (tokens[cursor].kind != gltfx_gfss_token_kind::close_square) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(open_bracket, k_expected_closing_square_bracket)};
    }
    cursor += 1;
    return {.ok = true,
            .selector =
                gfss_simple_selector{.kind = gfss_simple_selector_kind::attribute,
                                     .name = identifier_text(name.lexeme),
                                     .raw_argument = {},
                                     .attribute_operator = op.op,
                                     .has_attribute_value = true,
                                     .attribute_value = decode_css_escapes(value.text, value.mode),
                                     .not_selectors = {}},
            .diagnostic = {}};
}

// `tokens[index]` is the "[" that opens an attribute selector
// (selector_ast.hpp's own gfss_simple_selector_kind::attribute) - this
// file's own top comment names the grammar and why it needs neither a
// loop nor recursion. Advances `index` past the whole "[...]" on
// success.
[[nodiscard]] simple_selector_outcome parse_attribute_selector(const token_span tokens,
                                                               std::size_t &index) {
    const gltfx_gfss_token &open_bracket = tokens[index];
    std::size_t cursor = index + 1;
    skip_whitespace(tokens, cursor);
    if (tokens[cursor].kind != gltfx_gfss_token_kind::ident) {
        return {.ok = false,
                .selector = {},
                .diagnostic = make_diagnostic(tokens[cursor], k_expected_attribute_name)};
    }
    const gltfx_gfss_token &name = tokens[cursor];
    ++cursor;
    skip_whitespace(tokens, cursor);

    if (tokens[cursor].kind == gltfx_gfss_token_kind::close_square) {
        index = cursor + 1;
        return {.ok = true,
                .selector = gfss_simple_selector{.kind = gfss_simple_selector_kind::attribute,
                                                 .name = identifier_text(name.lexeme),
                                                 .raw_argument = {},
                                                 .attribute_value = {},
                                                 .not_selectors = {}},
                .diagnostic = {}};
    }

    simple_selector_outcome outcome =
        parse_attribute_comparison(tokens, cursor, name, open_bracket);
    if (outcome.ok) {
        index = cursor;
    }
    return outcome;
}

struct compound_parse_outcome {
    bool ok = false;
    gfss_compound_selector compound{};
    gltfx_gfss_diagnostic diagnostic{};
};

// A simple selector that is one token on its own: a type name, an #id or the
// universal `*`. Returns nothing when the token is none of those.
[[nodiscard]] std::optional<simple_selector_outcome>
parse_type_id_or_universal(const gltfx_gfss_token &tok, std::size_t &index) {
    if (tok.kind == gltfx_gfss_token_kind::ident) {
        const gfss_simple_selector selector{.kind = gfss_simple_selector_kind::type,
                                            .name = identifier_text(tok.lexeme),
                                            .raw_argument = {},
                                            .attribute_value = {},
                                            .not_selectors = {}};
        ++index;
        return simple_selector_outcome{.ok = true, .selector = selector, .diagnostic = {}};
    }
    if (tok.kind == gltfx_gfss_token_kind::hash) {
        const gfss_simple_selector selector{.kind = gfss_simple_selector_kind::id_selector,
                                            .name = identifier_text(tok.lexeme.substr(1)),
                                            .raw_argument = {},
                                            .attribute_value = {},
                                            .not_selectors = {}};
        ++index;
        return simple_selector_outcome{.ok = true, .selector = selector, .diagnostic = {}};
    }
    if (tok.kind == gltfx_gfss_token_kind::delim && tok.lexeme == std::string_view{"*"}) {
        ++index;
        return simple_selector_outcome{
            .ok = true,
            .selector = gfss_simple_selector{.kind = gfss_simple_selector_kind::universal,
                                             .name = {},
                                             .raw_argument = {},
                                             .attribute_value = {},
                                             .not_selectors = {}},
            .diagnostic = {}};
    }
    return std::nullopt;
}

// One simple selector, glued directly (no whitespace, no combinator)
// onto whatever `index` already points to - a single dispatch step of
// parse_compound_selector()'s own loop, split out so that loop stays
// under CONTRACT.md SS6.2's own line/nesting limits (GODS_LAWS.md
// GL-17). Returns std::nullopt for a token kind that cannot start (or
// continue) a compound selector - the caller reads that as "the
// compound selector ends here", never as an error by itself.
// NOEXCEPT-ALLOC-B8 fatia F5, EXTENSAO AUTORIZADA PELO LIDER (18/09/2026):
// NOT noexcept anymore - the last link of this chain: this function
// calls parse_pseudo_selector() above, and is itself called directly
// by parse_compound_selector() (fixed earlier in this SAME fatia), so
// removing noexcept here closes the gap between the two.
[[nodiscard]] std::optional<simple_selector_outcome>
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
parse_one_simple_selector(const token_span tokens, std::size_t &index,
                          const parse_context &context) {
    const gltfx_gfss_token &tok = tokens[index];
    if (auto named = parse_type_id_or_universal(tok, index)) {
        return named;
    }
    if (tok.kind == gltfx_gfss_token_kind::delim && tok.lexeme == std::string_view{"."}) {
        return parse_class_selector(tokens, index);
    }
    if (tok.kind == gltfx_gfss_token_kind::colon) {
        if (starts_pseudo_element(tokens, index)) {
            return parse_pseudo_element(tokens, index);
        }
        return parse_pseudo_selector(tokens, index, context);
    }
    if (tok.kind == gltfx_gfss_token_kind::open_square) {
        return parse_attribute_selector(tokens, index);
    }
    return std::nullopt;
}

// One compound selector: one or more simple selectors with nothing
// between them (selector_ast.hpp's own gfss_compound_selector). Fails
// ONLY when zero simple selectors are found at `index` - never after
// at least one has already been accepted (an unrecognized token there
// simply ends the compound, the SAME "stop the loop, do not fail"
// shape parse_complex_selector() below uses for its own combinator
// loop).
// NOEXCEPT-ALLOC-B8 fatia F5 (/var/tmp/glintfx-plan/plano-conserto-
// noexcept.md sec. "F5", GODS_LAWS.md GL-20/GL-22, ESCOPO.md Decisao 8):
// NOT noexcept anymore - compound.simple_selectors.push_back() below
// can throw std::bad_alloc. This function's own caller,
// parse_complex_selector() below, is ALSO stripped of noexcept by this
// SAME fatia, so the exception keeps propagating up to parse_selector_
// list_impl() (never noexcept) without crossing a noexcept boundary.
[[nodiscard]] compound_parse_outcome
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
parse_compound_selector(const token_span tokens, std::size_t &index, const parse_context &context) {
    gfss_compound_selector compound;
    for (;;) {
        auto one = parse_one_simple_selector(tokens, index, context);
        if (!one.has_value()) {
            break;
        }
        if (!one->ok) {
            return {.ok = false, .compound = {}, .diagnostic = one->diagnostic};
        }
        compound.simple_selectors.push_back(one->selector);
    }
    if (compound.simple_selectors.empty()) {
        return {.ok = false,
                .compound = {},
                .diagnostic = make_diagnostic(tokens[index], k_expected_simple_selector)};
    }
    return {.ok = true, .compound = std::move(compound), .diagnostic = {}};
}

struct complex_parse_outcome {
    bool ok = false;
    gfss_complex_selector complex_selector{};
    gltfx_gfss_diagnostic diagnostic{};
};

// Charges one combinator against the declared bound of ONE complex selector
// (CADEIA-DE-COMBINADORES-SEM-TETO, D-WP1-0120). `spent` is compared BEFORE
// it grows, so the count cannot wrap. A refusal points at the combinator
// that passed the bound, never at the text after it - the analysis stops
// there, the same position convention parse_not_argument() already uses.
[[nodiscard]] std::optional<complex_parse_outcome>
charge_combinator(const token_span tokens, std::size_t combinator_index, std::size_t &spent,
                  const selector_parse_limits &limits) {
    if (spent < limits.max_combinators_per_complex_selector) {
        ++spent;
        return std::nullopt;
    }
    return complex_parse_outcome{
        .ok = false,
        .complex_selector = {},
        .diagnostic = make_diagnostic(tokens[combinator_index], k_expected_combinator_chain_limit)};
}

// One complex selector: a head compound selector, then zero or more
// (combinator, compound) pairs (selector_ast.hpp's own gfss_complex_
// selector). An explicit combinator delim ('>'/'+'/'~') always wins
// over the implicit descendant reading; a descendant combinator is
// only tried when whitespace was actually skipped AND what follows is
// not the end of this complex selector (a comma or eof) - trying it
// unconditionally would misreport trailing whitespace before a comma
// as "expected a simple selector".
// NOEXCEPT-ALLOC-B8 fatia F5 (/var/tmp/glintfx-plan/plano-conserto-
// noexcept.md sec. "F5", GODS_LAWS.md GL-20/GL-22, ESCOPO.md Decisao 8):
// NOT noexcept anymore - complex_selector.rest.push_back() below can
// throw std::bad_alloc, and this function's own caller, parse_
// selector_list_impl() below, was never noexcept in the first place.
[[nodiscard]] complex_parse_outcome
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
parse_complex_selector(const token_span tokens, std::size_t &index, const parse_context &context) {
    auto head = parse_compound_selector(tokens, index, context);
    if (!head.ok) {
        return {.ok = false, .complex_selector = {}, .diagnostic = head.diagnostic};
    }
    gfss_complex_selector complex_selector{.head = std::move(head.compound), .rest = {}};
    std::size_t combinators_seen = 0;

    for (;;) {
        const std::size_t separator_index = index;
        const bool skipped_whitespace = skip_whitespace(tokens, index);
        const std::optional<gfss_combinator> explicit_combinator =
            explicit_combinator_from(tokens[index]);
        const bool at_list_boundary = tokens[index].kind == gltfx_gfss_token_kind::comma ||
                                      tokens[index].kind == gltfx_gfss_token_kind::eof;

        if (!explicit_combinator.has_value() && (!skipped_whitespace || at_list_boundary)) {
            break;
        }
        const std::size_t at = explicit_combinator.has_value() ? index : separator_index;
        if (auto refusal = charge_combinator(tokens, at, combinators_seen, context.limits)) {
            return *refusal;
        }
        const gfss_combinator combinator =
            explicit_combinator.value_or(gfss_combinator::descendant);
        if (explicit_combinator.has_value()) {
            ++index;
            skip_whitespace(tokens, index);
        }
        auto next = parse_compound_selector(tokens, index, context);
        if (!next.ok) {
            return {.ok = false, .complex_selector = {}, .diagnostic = next.diagnostic};
        }
        complex_selector.rest.push_back(
            gfss_combined_selector{.combinator = combinator, .compound = std::move(next.compound)});
    }
    return {.ok = true, .complex_selector = std::move(complex_selector), .diagnostic = {}};
}

// The recursive core, defined here (after parse_complex_selector, which
// it calls) but forward-declared near the top of this anonymous
// namespace so parse_not_argument() above could already call it -
// GFSS-SEL-PARSE-NOT's own recursion (TODO.md, 05/09/2026): `depth`
// counts how many `:not()` this call is already nested inside (0 for
// the top-level call the public parse_selector_list() below makes, one
// more each time attach_not_argument() recurses).
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_max_not_nesting_depth (see top comment).
[[nodiscard]] selector_parse_result parse_selector_list_impl(std::string_view text,
                                                             const parse_context &context) {
    // Unbounded ceilings (detail::k_unbounded_tokenize_options); only
    // out_of_memory can come back, and it goes out as bad_alloc, as before.
    const auto tokenized = gltfx_gfss_tokenize(text, detail::k_unbounded_tokenize_options);
    if (tokenized.has_error()) {
        throw std::bad_alloc{};
    }
    const token_span tokens = tokenized.value().tokens();
    std::size_t index = 0;
    skip_whitespace(tokens, index);

    gfss_selector_list list;
    for (;;) {
        auto complex_result = parse_complex_selector(tokens, index, context);
        if (!complex_result.ok) {
            return {.ok = false, .value = {}, .diagnostic = complex_result.diagnostic};
        }
        list.selectors.push_back(std::move(complex_result.complex_selector));

        skip_whitespace(tokens, index);
        const gltfx_gfss_token &tok = tokens[index];
        if (tok.kind == gltfx_gfss_token_kind::comma) {
            ++index;
            skip_whitespace(tokens, index);
            continue;
        }
        if (tok.kind == gltfx_gfss_token_kind::eof) {
            break;
        }
        return {.ok = false,
                .value = {},
                .diagnostic = make_diagnostic(tok, k_expected_comma_or_end_of_selector_list)};
    }
    return {.ok = true, .value = std::move(list), .diagnostic = {}};
}

} // namespace

selector_parse_result parse_selector_list(std::string_view text) {
    return parse_selector_list(text, selector_parse_limits{});
}

selector_parse_result parse_selector_list(std::string_view text,
                                          const selector_parse_limits &limits) {
    return parse_selector_list_impl(text, parse_context{.not_depth = 0, .limits = limits});
}

} // namespace glintfx::style::detail
