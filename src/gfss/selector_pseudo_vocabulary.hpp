// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "named_colors.hpp"

// selector_pseudo_vocabulary.hpp - GFSS-SEL-PARSE-CORE, private helper
// (GODS_LAWS.md GL-17/GL-27/GL-40, ESCOPO.md SS4 decision 3 "seletor
// completo na v1"): the closed lists of pseudo-class NAMES this
// fatia's own service order enumerates - the 14 argument-less ones
// (GLINTFX_GFSS_SIMPLE_PSEUDO_LIST) and the 5 this fatia recognizes BY
// NAME without analyzing their argument
// (GLINTFX_GFSS_FUNCTIONAL_PSEUDO_LIST) - answers exactly one
// question, "is this name a KNOWN pseudo-class of its own kind",
// distinct from selector_ast.hpp (what the MATCHED shape looks like)
// and selector_parse.cpp (WHEN this lookup applies to a token stream).
//
// A THIRD LIST, GLINTFX_GFSS_PSEUDO_ELEMENT_LIST, ADDED BY GFSS-SEL-
// PARSE-PSEUDO-ELEMENT (TODO.md, 05/09/2026, GODS_LAWS.md GL-28 decision
// 11 of 26/08/2026: "::before e ::after entram na v1"): the two
// pseudo-ELEMENT names, matched the SAME closed-membership way as the
// two pseudo-CLASS lists above, but never merged into either of
// them - a pseudo-element is a DIFFERENT grammar sigil ("::", not ":",
// selector_parse.cpp's own starts_pseudo_element() is what tells them
// apart on the token stream) and a different selector_ast.hpp kind
// (gfss_simple_selector_kind::pseudo_element), so sharing a table with
// the single-colon forms would let a name meant for one sigil silently
// answer for the other.
//
// SAME X-MACRO TECHNIQUE token.hpp/diagnostic_vocabulary.hpp/
// color_diagnostic_vocabulary.hpp ALREADY USE, for the SAME reason
// (GODS_LAWS.md GL-40 achado 1 of 26/08/2026): the count gfss_selector_
// parse_test.cpp claims to sweep is DERIVED from these two lists, not
// a hand-copied literal - a 15th simple pseudo-class or 6th functional
// one added here with no matching test row makes that test's own
// static_assert fail to COMPILE, never silently pass 15/14 or 6/5.
// Private to this header - defined and #undef'd immediately below.
//
// EACH LIST TAKES ONE STRING LITERAL PER ENTRY, NOT AN (identifier,
// string) PAIR THE WAY gfss_combinator_table (selector_ast.hpp) DOES:
// most of these 19 names contain a hyphen ("focus-visible",
// "nth-last-of-type"), which cannot spell a C++ identifier - and
// nothing here needs a per-entry NAMED constant the way
// color_diagnostic_vocabulary.hpp's own k_color_expected_##name
// constants do (each of THOSE is referenced by name at an individual
// call site in color_parse.cpp; a pseudo-class name is only ever
// checked by MEMBERSHIP in the whole list, is_known_simple_pseudo()/
// is_known_functional_pseudo() below, never by its own identifier) -
// so the simpler, single-string-literal-per-entry form is the correct
// one here, not a shortcut.
//
// THE LIST IS A FACT, READ FROM THE SERVICE ORDER THAT OPENED THIS
// FATIA (GODS_LAWS.md GL-27): TODO.md's own GFSS-SEL-PARSE-CORE row
// names all 14 simple pseudo-classes and the 5 functional ones by name
// (cross-referenced by GFSS-SEL-PARSE-NTH/GFSS-SEL-PARSE-NOT's own
// rows, which consume the raw argument this fatia only guards) - this
// file is that enumeration made machine-readable, not a fresh reading
// of the CSS Selectors Level 4 spec.
//
// ASCII CASE-INSENSITIVE, SAME RULE named_colors.hpp's OWN
// ascii_case_insensitive_equal() ALREADY ESTABLISHES for THIS track's
// keyword matching (CSS Syntax Module Level 3's own <ident-token>
// match rule, the same one gfss's own function-name matching already
// relies on) - is_known_simple_pseudo()/is_known_functional_pseudo()
// below reuse that SAME function: a THIRD real call site, past
// CONTRACT.md SS6's "three occurrences" bar for a shared helper (the
// first two are named_colors.cpp's own table lookup and
// color_parse.cpp's function-name match).

namespace glintfx::style::detail {

#define GLINTFX_GFSS_SIMPLE_PSEUDO_LIST(X)                                                         \
    X("hover")                                                                                     \
    X("active")                                                                                    \
    X("focus")                                                                                     \
    X("focus-visible")                                                                             \
    X("checked")                                                                                   \
    X("first-child")                                                                               \
    X("last-child")                                                                                \
    X("only-child")                                                                                \
    X("first-of-type")                                                                             \
    X("last-of-type")                                                                              \
    X("only-of-type")                                                                              \
    X("empty")                                                                                     \
    X("placeholder-shown")                                                                         \
    X("scope")

// "not" itself cannot name a C++ identifier in this file's macro
// arguments the way GLINTFX_GFSS_COMBINATOR_LIST's entries do
// (selector_ast.hpp) - it is a C++ KEYWORD (an alternative token for
// `!`, [lex.key]), not merely a reserved library name - which is
// exactly why this list (unlike that one) takes a bare string literal
// per entry and never an identifier at all.
#define GLINTFX_GFSS_FUNCTIONAL_PSEUDO_LIST(X)                                                     \
    X("nth-child")                                                                                 \
    X("nth-last-child")                                                                            \
    X("nth-of-type")                                                                               \
    X("nth-last-of-type")                                                                          \
    X("not")

inline constexpr std::size_t k_simple_pseudo_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_SIMPLE_PSEUDO_COUNT_ONE(text) ++count;
    GLINTFX_GFSS_SIMPLE_PSEUDO_LIST(GLINTFX_GFSS_SIMPLE_PSEUDO_COUNT_ONE)
#undef GLINTFX_GFSS_SIMPLE_PSEUDO_COUNT_ONE
    return count;
}();

inline constexpr std::array<std::string_view, k_simple_pseudo_count> k_simple_pseudo_names{
#define GLINTFX_GFSS_SIMPLE_PSEUDO_ARRAY_ONE(text) std::string_view{text},
    GLINTFX_GFSS_SIMPLE_PSEUDO_LIST(GLINTFX_GFSS_SIMPLE_PSEUDO_ARRAY_ONE)
#undef GLINTFX_GFSS_SIMPLE_PSEUDO_ARRAY_ONE
};

#undef GLINTFX_GFSS_SIMPLE_PSEUDO_LIST

inline constexpr std::size_t k_functional_pseudo_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_FUNCTIONAL_PSEUDO_COUNT_ONE(text) ++count;
    GLINTFX_GFSS_FUNCTIONAL_PSEUDO_LIST(GLINTFX_GFSS_FUNCTIONAL_PSEUDO_COUNT_ONE)
#undef GLINTFX_GFSS_FUNCTIONAL_PSEUDO_COUNT_ONE
    return count;
}();

inline constexpr std::array<std::string_view, k_functional_pseudo_count> k_functional_pseudo_names{
#define GLINTFX_GFSS_FUNCTIONAL_PSEUDO_ARRAY_ONE(text) std::string_view{text},
    GLINTFX_GFSS_FUNCTIONAL_PSEUDO_LIST(GLINTFX_GFSS_FUNCTIONAL_PSEUDO_ARRAY_ONE)
#undef GLINTFX_GFSS_FUNCTIONAL_PSEUDO_ARRAY_ONE
};

#undef GLINTFX_GFSS_FUNCTIONAL_PSEUDO_LIST

[[nodiscard]] constexpr bool is_known_simple_pseudo(std::string_view name) noexcept {
    for (const auto &candidate : k_simple_pseudo_names) {
        if (ascii_case_insensitive_equal(name, candidate)) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] constexpr bool is_known_functional_pseudo(std::string_view name) noexcept {
    for (const auto &candidate : k_functional_pseudo_names) {
        if (ascii_case_insensitive_equal(name, candidate)) {
            return true;
        }
    }
    return false;
}

// The two pseudo-ELEMENT names GFSS-SEL-PARSE-PSEUDO-ELEMENT's own
// service order names (this file's own header comment above) - never
// the single-colon legacy CSS2.1 spelling (":before"/":after"), which
// this fatia does not add and which stays covered, unchanged, by
// GLINTFX_GFSS_SIMPLE_PSEUDO_LIST's own absence of those two names
// (gfss_selector_parse_test.cpp's own regression proof).
#define GLINTFX_GFSS_PSEUDO_ELEMENT_LIST(X)                                                        \
    X("before")                                                                                    \
    X("after")

inline constexpr std::size_t k_pseudo_element_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_PSEUDO_ELEMENT_COUNT_ONE(text) ++count;
    GLINTFX_GFSS_PSEUDO_ELEMENT_LIST(GLINTFX_GFSS_PSEUDO_ELEMENT_COUNT_ONE)
#undef GLINTFX_GFSS_PSEUDO_ELEMENT_COUNT_ONE
    return count;
}();

inline constexpr std::array<std::string_view, k_pseudo_element_count> k_pseudo_element_names{
#define GLINTFX_GFSS_PSEUDO_ELEMENT_ARRAY_ONE(text) std::string_view{text},
    GLINTFX_GFSS_PSEUDO_ELEMENT_LIST(GLINTFX_GFSS_PSEUDO_ELEMENT_ARRAY_ONE)
#undef GLINTFX_GFSS_PSEUDO_ELEMENT_ARRAY_ONE
};

#undef GLINTFX_GFSS_PSEUDO_ELEMENT_LIST

[[nodiscard]] constexpr bool is_known_pseudo_element(std::string_view name) noexcept {
    for (const auto &candidate : k_pseudo_element_names) {
        if (ascii_case_insensitive_equal(name, candidate)) {
            return true;
        }
    }
    return false;
}

// A FOURTH LIST, GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_LIST, ADDED BY
// GFSS-SEL-REJECT-ORPHAN (TODO.md, GODS_LAWS.md GL-20/GL-40, decision of
// the leader in ESCOPO.md's own "As seis decisoes da manha de 02/09"
// SS1, verbatim "Recusar na leitura da folha"): the CLOSED subset of
// GLINTFX_GFSS_SIMPLE_PSEUDO_LIST above whose name is syntactically
// known but that none of the eight facts the public node contract
// exposes (docs/node-view-and-matching.md's own "gap 1", compound_
// match.cpp's own note_pseudo_class_selector() comment) can ever
// answer, and that no future matching slice owns either -
// ":placeholder-shown" is the only member today. This is NOT the same
// question GLINTFX_GFSS_SIMPLE_PSEUDO_LIST answers ("is this name
// pseudo-class vocabulary at all") - it is a narrower one, "of the
// names that ARE vocabulary, which one can this library's contract
// never honor". ":scope" and every structural/state name stay OUT of
// this list on purpose: each already has an assigned owner (state_
// pseudo_class_table.hpp for the five states, structural_match.hpp for
// the seven structural ones, GFSS-MATCH-COMBINE for ":scope" anchoring)
// even where today's matcher still answers `deferred` for lack of that
// owner's OWN fatia yet landing - "not yet wired" is not "orphaned".
// Before this fatia, a leaf writing ":placeholder-shown" was accepted
// at parse time and would simply never match, in silence - the same
// "aceitar e nunca casar e falha silenciosa" the leader's own decision
// named. Does NOT touch the eight-fact contract itself
// (include/glintfx/gfui/node_view.hpp) - the leader's own order for
// this fatia, verbatim in TODO.md: "Nao mexe no contrato dos oito".
#define GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_LIST(X) X("placeholder-shown")

inline constexpr std::size_t k_orphan_simple_pseudo_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_COUNT_ONE(text) ++count;
    GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_LIST(GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_COUNT_ONE)
#undef GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_COUNT_ONE
    return count;
}();

inline constexpr std::array<std::string_view, k_orphan_simple_pseudo_count>
    k_orphan_simple_pseudo_names{
#define GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_ARRAY_ONE(text) std::string_view{text},
        GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_LIST(GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_ARRAY_ONE)};
#undef GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_ARRAY_ONE

#undef GLINTFX_GFSS_ORPHAN_SIMPLE_PSEUDO_LIST

// `name` is already known to satisfy is_known_simple_pseudo() above -
// this asks the NARROWER question, whether the contract can ever
// answer it. selector_parse.cpp's own parse_pseudo_selector() calls
// this ONLY after is_known_simple_pseudo() already returned true, the
// same ordering GFSS-SEL-PARSE-CORE's own two-question split (list
// membership, then argument analysis) already establishes for the
// functional pseudo-classes.
[[nodiscard]] constexpr bool is_orphan_simple_pseudo(std::string_view name) noexcept {
    for (const auto &candidate : k_orphan_simple_pseudo_names) {
        if (ascii_case_insensitive_equal(name, candidate)) {
            return true;
        }
    }
    return false;
}

} // namespace glintfx::style::detail
