// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include <glintfx/export.hpp>

// keyword.hpp - part of the gfss property registry:
// the closed enumeration of every SIMPLE value word a gfss property's
// own accepted grammar names as a bare alternative (`display: block |
// flex | none`, `position: static | relative | absolute`, and so on) -
// a ONE-WAY DOOR, same append-only freeze discipline as property.hpp's
// own gltfx_gfss_property.
//
// WHAT IS DELIBERATELY NOT HERE (what the registry leaves unfrozen:
// shorthands, how a sheet names an image, how it names a font): a
// color name (`black`, `transparent`), a font alias
// (`sans-serif`), an easing name (`ease`), an animation/`@keyframes`
// name, or any other identifier from an OPEN or separately-owned
// vocabulary is carried as raw text in a gltfx_gfss_value's own
// `keyword_text` field (value.hpp's own "keyword carries raw text, no
// special-casing" rule) - it is NEVER a member of this enum. This
// enum only closes the SIMPLE, single-token alternatives the property
// registry's own property table spells out with `|` between backticks
// (plus the handful of bare single-word alternatives mixed into a
// longer grammar cell, e.g. `border-image-repeat`'s own `stretch`).
// The composite grammars the registry itself declares out of scope
// (<shadow>, <transform-list>, <easing>, <filter-function-list>,
// <image>, <position>) keep their own open vocabulary outside this
// file, decided by the code that reads them.
//
// THE RESERVED-WORD SUFFIX IS A RULE, NOT A LIST OF TWO: the C++
// identifier of a sheet value is the word itself in snake_case, and
// when the word is reserved in C++ (or is an alternative token), the
// identifier takes the suffix `_keyword`. The GENERAL
// rule - see `gfss_property_registry_test`'s own case
// keyword_reserved_word_suffix_rule_is_general_not_a_hardcoded_
// pair_of_two - enumerates the FULL closed C++23 reserved-word list
// (keywords AND alternative tokens - "and"/"or"/"not"/"xor"/"bitand"/
// "bitor"/"compl"/"and_eq"/"or_eq"/"xor_eq"/"not_eq") against every
// enumerator below - the two members actually needing the suffix
// today (`auto_keyword`, sheet spelling "auto"; `static_keyword`,
// sheet spelling "static") are a MEASURED RESULT of applying the rule
// to this v1's own 56-word vocabulary, never a hardcoded pair a future
// word could silently miss. gltfx_gfss_keyword_name() below always
// returns the SHEET spelling, without the suffix - the suffix exists
// only to keep the C++ identifier itself legal, never to change what
// the author of a gfss sheet writes.
//
// SAME X-MACRO / MECHANICAL-COUNT DISCIPLINE AS value.hpp: the enum and
// its count both derive from ONE list
// below, so a word added to it without a matching name-table row in
// keyword_kind.cpp fails to COMPILE (that file's own static_assert),
// never silently returns "unknown" at runtime for a real member.

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the framework's versioning and compatibility promises: its functions
// and types may change, or be removed, in any later release, without a
// MAJOR version bump.

namespace glintfx::style {

// GLINTFX_GFSS_KEYWORD_LIST(X) - the closed set of 56 SIMPLE value
// words v1 recognizes (every backtick-delimited `|`-alternative cell
// of the registry's property table, mechanically extracted and
// de-duplicated - see this file's own header comment for what is
// deliberately excluded). Alphabetical, NOT the table's row order: unlike
// property.hpp's own gltfx_gfss_property, a keyword's numeric value
// carries no append-only contract of its own (nothing in the registry
// exposes a keyword's numeric id publicly) - alphabetical is simply
// the most reviewable order for a flat word list this size.
#define GLINTFX_GFSS_KEYWORD_LIST(X)                                                               \
    X(absolute)                                                                                    \
    X(all)                                                                                         \
    X(alternate)                                                                                   \
    X(alternate_reverse)                                                                           \
    X(auto_keyword)                                                                                \
    X(backwards)                                                                                   \
    X(baseline)                                                                                    \
    X(block)                                                                                       \
    X(border_box)                                                                                  \
    X(both)                                                                                        \
    X(center)                                                                                      \
    X(clip)                                                                                        \
    X(column)                                                                                      \
    X(column_reverse)                                                                              \
    X(contain)                                                                                     \
    X(content_box)                                                                                 \
    X(cover)                                                                                       \
    X(ellipsis)                                                                                    \
    X(fill)                                                                                        \
    X(flex)                                                                                        \
    X(flex_end)                                                                                    \
    X(flex_start)                                                                                  \
    X(forwards)                                                                                    \
    X(hidden)                                                                                      \
    X(infinite)                                                                                    \
    X(left)                                                                                        \
    X(medium)                                                                                      \
    X(multiply)                                                                                    \
    X(no_repeat)                                                                                   \
    X(none)                                                                                        \
    X(normal)                                                                                      \
    X(nowrap)                                                                                      \
    X(paused)                                                                                      \
    X(pixelated)                                                                                   \
    X(plus_lighter)                                                                                \
    X(relative)                                                                                    \
    X(repeat)                                                                                      \
    X(repeat_x)                                                                                    \
    X(repeat_y)                                                                                    \
    X(reverse)                                                                                     \
    X(right)                                                                                       \
    X(row)                                                                                         \
    X(row_reverse)                                                                                 \
    X(running)                                                                                     \
    X(screen)                                                                                      \
    X(solid)                                                                                       \
    X(space_around)                                                                                \
    X(space_between)                                                                               \
    X(space_evenly)                                                                                \
    X(static_keyword)                                                                              \
    X(stretch)                                                                                     \
    X(thick)                                                                                       \
    X(thin)                                                                                        \
    X(visible)                                                                                     \
    X(wrap)                                                                                        \
    X(wrap_reverse)

// std::uint16_t is the base type the registry specification names
// for this enum - NOT the smallest type that fits today's 56
// members (clang-tidy's own performance-enum-size would suggest
// std::uint8_t, the base value.hpp's own smaller closed enums use).
// Left wider because the ratified specification names it explicitly,
// the same way property.hpp's own gltfx_gfss_property is - narrowing
// it to satisfy a lint warning would reopen a ratified decision, not
// fix a lint detail.
enum class gltfx_gfss_keyword : std::uint16_t { // NOLINT(performance-enum-size) reason: see the
                                                // paragraph above
#define GLINTFX_GFSS_KEYWORD_ENUMERATOR(name) name,
    GLINTFX_GFSS_KEYWORD_LIST(GLINTFX_GFSS_KEYWORD_ENUMERATOR)
#undef GLINTFX_GFSS_KEYWORD_ENUMERATOR
};

// Mechanically counted from GLINTFX_GFSS_KEYWORD_LIST above - never a
// hand-copied literal (same reasoning as value.hpp's own gltfx_gfss_
// value_kind_count).
inline constexpr std::size_t gltfx_gfss_keyword_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_KEYWORD_COUNT_ONE(name) ++count;
    GLINTFX_GFSS_KEYWORD_LIST(GLINTFX_GFSS_KEYWORD_COUNT_ONE)
#undef GLINTFX_GFSS_KEYWORD_COUNT_ONE
    return count;
}();

#undef GLINTFX_GFSS_KEYWORD_LIST

// Returns the SHEET spelling of `keyword` (e.g. "auto" for
// gltfx_gfss_keyword::auto_keyword, "space-between" for ::space_
// between) - never the C++ identifier, and never a sentence: it is a
// stable identifier your code can match on, in no human language.
// Defined in keyword_kind.cpp, same table/
// static_assert technique as value.hpp's own gltfx_gfss_value_kind_
// name(). noexcept, never undefined behavior: a `keyword` outside the
// table returns "unknown".
[[nodiscard]] GLINTFX_API std::string_view
gltfx_gfss_keyword_name(gltfx_gfss_keyword keyword) noexcept;

} // namespace glintfx::style
