// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

#include <glintfx/export.hpp>

// gfss/value.hpp: the closed representation every gfss declaration
// value decodes into, and the closed enums of the units gfss
// recognizes (see this header's own comments below for the
// natures and the unit enums' own provenance). The property
// registry already depends on this file to store a
// property's own `initial` value, so a change to this layout changes
// what gltfx_gfss_property_initial() returns too; while this header is
// EXPERIMENTAL (below), such a change needs no MAJOR version bump.
//
// SEVEN NATURES, NEVER CONVERTED INTO ONE ANOTHER AT THIS LAYER
// (they NEVER turn into one another while a sheet is read): a keyword,
// a bare <number> (flex-grow/
// flex-shrink are pure numbers, not lengths), a bare <integer>
// (distinct from <number> - a slot expecting a count silently
// receiving a decimal would be exactly the defect the split exists
// to prevent), a <length> (a number WITH a unit), a <percentage>
// that STAYS a percentage - it never becomes a length during decode -
// and an <angle> and a <time>, each with its own unit enum (see below).
// gltfx_gfss_value below is a plain, FLAT aggregate carrying one field
// per nature (never a std::variant/union) - the SAME "always carries
// every field regardless of kind" shape token.hpp's own
// gltfx_gfss_token already uses (that type's `lexeme, line, column,
// diagnostic` are all present whatever `kind` is): trivially copyable,
// no owned resource (Rule of Zero), safe to pass
// and return by value across the .so/.dll boundary the SAME way
// gltfx_gfss_token/gltfx_gfss_diagnostic already are - keeping this
// shape instead of a tagged union avoids the union-of-non-trivial-
// members plumbing (a std::string_view member forces every OTHER
// union member to lose its own default member initializer) for a
// value type that is never on this project's own measured hot path
// (profile before optimizing - color.hpp and err.hpp
// both made the identical "flat over packed" call already, for the
// identical reason).
//
// WHY THIS IS NOT std::variant<...> (design tension, deliberately
// declared, not silently picked): gltfx_rslt<T>'s
// own internal std::variant is safe
// because gltfx_rslt<T> is a TEMPLATE, instantiated fresh in the
// CONSUMER's own compiled code every time - std::variant never
// crosses the .so/.dll boundary as a fixed, pre-compiled layout there.
// gltfx_gfss_value is not a template: the property registry's own design
// means a FIXED-LAYOUT array of these lives inside glintfx's
// own compiled registry table, so this type's byte-for-byte layout has
// to be something every compiler on all five platforms lays out
// identically - a plain aggregate of scalar/string_view fields is that
// (the same guarantee gltfx_gfss_token/gltfx_gfss_diagnostic already
// rely on); std::variant's own layout is implementation-defined, not
// specified to be byte-identical across compilers.
//
// KEYWORD CARRIES RAW TEXT, NO SPECIAL-CASING OF THE THREE UNIVERSAL
// KEYWORDS (the ones that inherit, reset to the initial value and
// undo: their meaning lives in the inheritance resolver, their
// representation in this file): `inherit`/`initial`/`unset` decode
// through this SAME kind::keyword branch as any property-specific
// keyword (`block`, `border-box`) - this file only records THAT an
// ident was read, never WHAT it means. keyword_text is the token's own
// RAW lexeme (token.hpp's own "LEXEME IS THE RAW SOURCE SPAN" design
// choice, inherited here on purpose, not re-litigated): escape
// sequences inside the ident are not resolved.
//
// LENGTH UNITS - 16 of them: screen (px, dp); letter-relative (em,
// rem, ex, ch, lh); window-relative (vw, vh, vmin, vmax); physical
// (in, cm, mm, pt, pc). gltfx_gfss_length_unit_count
// is derived mechanically FROM the list below, never hand-copied -
// the SAME discipline token.hpp's own gltfx_gfss_token_kind_count
// follows, so the enum and its count cannot drift apart.
//
// PHYSICAL UNITS' OWN FIXED RATIO (96 screen points per inch:
// 96dp = 1in) is the value resolver's OWN job, not this file's -
// this header only names in/cm/mm/pt/pc as members of the closed unit
// enum; converting a gltfx_gfss_length whose unit is one of them into
// screen pixels is a RESOLUTION step kept out of reading on purpose:
// nothing is converted while a sheet is parsed.
//
// ANGLE AND TIME: two more natures, each with its own closed unit
// enum - a four-member angle-unit enum, and
// a six-member time-unit enum (the five standard SI-symbol spellings
// plus `frames`, this library's own addition - see gltfx_gfss_time_
// unit's own comment below for its semantics).
//
// WHY ANGLE AND TIME ARE NOT LENGTHS, DECIDED HERE, NOT BY
// ACCIDENT: angle and time are physically distinct natures, and
// mixing them into the length field, behind a single enum, would join
// incompatible categories. DECISION: they
// are NOT merged. gltfx_gfss_angle and gltfx_gfss_time are their OWN
// plain-aggregate types, with their OWN closed unit enums
// (gltfx_gfss_angle_unit, gltfx_gfss_time_unit) - never the SAME enum
// gltfx_gfss_length_unit widened to also carry "deg"/"s", and never
// the SAME gltfx_gfss_length struct reused with a shared "generic
// dimension" unit field. A length, an angle and a duration are three
// PHYSICALLY INCOMPATIBLE dimensions - "5px + 3deg" is meaningless the
// same way "5 meters + 3 seconds" is meaningless in physics - and a
// consumer that can write gltfx_gfss_length{5.0, some_shared_enum_
// value_that_happens_to_mean_deg} would be handed a value the TYPE
// SYSTEM claims is a length but is actually an angle: exactly the
// silent-mixing defect that number, integer and length are already
// kept apart to prevent (mixing them hides errors), extended here to
// the two new categories on the SAME reasoning, not a new one. The cost of
// three parallel {magnitude, unit} layouts instead of one shared one is
// three enums and three name functions instead of one - paid once, in
// this pre-1.0 window (SOVERSION 0, no stability promised yet),
// against a defect that would
// otherwise be undetectable by the compiler AND by every closed-
// enumeration test this file's own discipline
// exists to make impossible to miss.

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the framework's versioning and compatibility promises: its functions
// and types may change, or be removed, in any later release, without a
// MAJOR version bump.

namespace glintfx::style {

// GLINTFX_GFSS_VALUE_KIND_LIST(X) - the closed set of value natures,
// generated the SAME X-macro way token.hpp's own GLINTFX_GFSS_
// TOKEN_KIND_LIST already is (enum and
// mechanically-derived count can never drift apart because both come
// from this ONE list) - private to this header, defined and #undef'd
// immediately below.
#define GLINTFX_GFSS_VALUE_KIND_LIST(X)                                                            \
    X(keyword)                                                                                     \
    X(number)                                                                                      \
    X(integer)                                                                                     \
    X(length)                                                                                      \
    X(percentage)                                                                                  \
    X(angle)                                                                                       \
    X(time)

enum class gltfx_gfss_value_kind : std::uint8_t {
#define GLINTFX_GFSS_VALUE_KIND_ENUMERATOR(name) name,
    GLINTFX_GFSS_VALUE_KIND_LIST(GLINTFX_GFSS_VALUE_KIND_ENUMERATOR)
#undef GLINTFX_GFSS_VALUE_KIND_ENUMERATOR
};

// Mechanically counted from GLINTFX_GFSS_VALUE_KIND_LIST above - never
// a hand-copied literal (see this header's own comment above, and
// value_kind.cpp's own k_value_kind_table/static_assert, which is what
// makes forgetting to register a new nature a COMPILE failure instead
// of a silent gap - prefer the form that breaks the build).
inline constexpr std::size_t gltfx_gfss_value_kind_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_VALUE_KIND_COUNT_ONE(name) ++count;
    GLINTFX_GFSS_VALUE_KIND_LIST(GLINTFX_GFSS_VALUE_KIND_COUNT_ONE)
#undef GLINTFX_GFSS_VALUE_KIND_COUNT_ONE
    return count;
}();

#undef GLINTFX_GFSS_VALUE_KIND_LIST

// Returns the IDENTIFIER of `kind` (e.g. "percentage"), never a
// sentence - defined in value_kind.cpp,
// alongside the hand-authored, static_assert-guarded table that is
// this header's own "add a nature without registering it and see it
// fail to compile" proof. noexcept, never
// undefined behavior: a `kind` outside this table returns "unknown",
// the SAME fallback gltfx_gfss_token_kind_name()/gltfx_err_code_name()
// already use.
[[nodiscard]] GLINTFX_API std::string_view
gltfx_gfss_value_kind_name(gltfx_gfss_value_kind kind) noexcept;

// GLINTFX_GFSS_LENGTH_UNIT_LIST(X) - the closed set of length units
// (see this header's own comment above for the provenance of this
// list's 16-member count). Grouped - screen (px, dp); font-relative
// (em, rem, ex, ch, lh); viewport-relative (vw, vh, vmin, vmax);
// physical, fixed-ratio (in, cm, mm, pt, pc) - purely for readability
// while reviewing; the enum itself carries no group information.
#define GLINTFX_GFSS_LENGTH_UNIT_LIST(X)                                                           \
    X(px)                                                                                          \
    X(dp)                                                                                          \
    X(em)                                                                                          \
    X(rem)                                                                                         \
    X(ex)                                                                                          \
    X(ch)                                                                                          \
    X(lh)                                                                                          \
    X(vw)                                                                                          \
    X(vh)                                                                                          \
    X(vmin)                                                                                        \
    X(vmax)                                                                                        \
    X(in)                                                                                          \
    X(cm)                                                                                          \
    X(mm)                                                                                          \
    X(pt)                                                                                          \
    X(pc)

enum class gltfx_gfss_length_unit : std::uint8_t {
#define GLINTFX_GFSS_LENGTH_UNIT_ENUMERATOR(name) name,
    GLINTFX_GFSS_LENGTH_UNIT_LIST(GLINTFX_GFSS_LENGTH_UNIT_ENUMERATOR)
#undef GLINTFX_GFSS_LENGTH_UNIT_ENUMERATOR
};

// Mechanically counted, same discipline as gltfx_gfss_value_kind_count
// above.
inline constexpr std::size_t gltfx_gfss_length_unit_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_LENGTH_UNIT_COUNT_ONE(name) ++count;
    GLINTFX_GFSS_LENGTH_UNIT_LIST(GLINTFX_GFSS_LENGTH_UNIT_COUNT_ONE)
#undef GLINTFX_GFSS_LENGTH_UNIT_COUNT_ONE
    return count;
}();

#undef GLINTFX_GFSS_LENGTH_UNIT_LIST

// Returns the IDENTIFIER of `unit` (e.g. "rem") - defined in
// value_kind.cpp, same table/static_assert technique as
// gltfx_gfss_value_kind_name() above, and this header's OTHER "add
// without registering, watch it fail to compile" proof.
[[nodiscard]] GLINTFX_API std::string_view
gltfx_gfss_length_unit_name(gltfx_gfss_length_unit unit) noexcept;

// A number WITH a unit - the payload of gltfx_gfss_value::length
// below. Plain aggregate, same ABI-safety shape as every other value
// type in this track.
struct gltfx_gfss_length {
    double magnitude = 0.0;
    gltfx_gfss_length_unit unit = gltfx_gfss_length_unit::px;
};

// GLINTFX_GFSS_ANGLE_UNIT_LIST(X) - the closed set of angle units
// (the four of the standard: CSS Values and Units Level 4's own <angle>
// production, W3C). Same
// X-macro/mechanical-count/static_assert discipline as the length unit
// list above - this header's own top comment (why angle and time are not
// lengths) is why this
// is its OWN enum, never appended to gltfx_gfss_length_unit.
#define GLINTFX_GFSS_ANGLE_UNIT_LIST(X)                                                            \
    X(deg)                                                                                         \
    X(rad)                                                                                         \
    X(grad)                                                                                        \
    X(turn)

enum class gltfx_gfss_angle_unit : std::uint8_t {
#define GLINTFX_GFSS_ANGLE_UNIT_ENUMERATOR(name) name,
    GLINTFX_GFSS_ANGLE_UNIT_LIST(GLINTFX_GFSS_ANGLE_UNIT_ENUMERATOR)
#undef GLINTFX_GFSS_ANGLE_UNIT_ENUMERATOR
};

// Mechanically counted, same discipline as gltfx_gfss_length_unit_count
// above.
inline constexpr std::size_t gltfx_gfss_angle_unit_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_ANGLE_UNIT_COUNT_ONE(name) ++count;
    GLINTFX_GFSS_ANGLE_UNIT_LIST(GLINTFX_GFSS_ANGLE_UNIT_COUNT_ONE)
#undef GLINTFX_GFSS_ANGLE_UNIT_COUNT_ONE
    return count;
}();

#undef GLINTFX_GFSS_ANGLE_UNIT_LIST

// Returns the IDENTIFIER of `unit` (e.g. "turn") - defined in
// value_kind.cpp, same table/static_assert technique as
// gltfx_gfss_length_unit_name() above.
[[nodiscard]] GLINTFX_API std::string_view
gltfx_gfss_angle_unit_name(gltfx_gfss_angle_unit unit) noexcept;

// A number WITH an angle unit - the payload of gltfx_gfss_value::angle
// below. NEVER converted into degrees (or any other member of this
// same enum) at this layer - the unit the author wrote is the unit
// this struct carries; normalizing is the value resolver's job, the exact
// same boundary gltfx_gfss_length's own comment already draws for
// physical units.
struct gltfx_gfss_angle {
    double magnitude = 0.0;
    gltfx_gfss_angle_unit unit = gltfx_gfss_angle_unit::deg;
};

// GLINTFX_GFSS_TIME_UNIT_LIST(X) - the closed set of time units.
// FIVE are the standard SI-symbol spellings (`s`/`ms`/`ns`, plus `min`
// and `h`), chosen over longer spellings of the framework's own
// because a spelling CSS itself does not use would
// REJECT every standard-authored stylesheet, the same reasoning that
// already justified accepting the physical length units - `h` and
// `min` have no CSS precedent but keep the same SI-symbol family.
// `frames` is this library's OWN SIXTH addition, with its own
// non-obvious semantics - see gltfx_gfss_value's own `duration` field
// comment below for the full consequence of that choice; this
// header only registers it as a valid unit lexeme, exactly like every
// other member of this enum, and does NOT resolve it (no 60 Hz
// arithmetic anywhere in this file - see that same comment for why).
#define GLINTFX_GFSS_TIME_UNIT_LIST(X)                                                             \
    X(ms)                                                                                          \
    X(s)                                                                                           \
    X(min)                                                                                         \
    X(h)                                                                                           \
    X(ns)                                                                                          \
    X(frames)

enum class gltfx_gfss_time_unit : std::uint8_t {
#define GLINTFX_GFSS_TIME_UNIT_ENUMERATOR(name) name,
    GLINTFX_GFSS_TIME_UNIT_LIST(GLINTFX_GFSS_TIME_UNIT_ENUMERATOR)
#undef GLINTFX_GFSS_TIME_UNIT_ENUMERATOR
};

// Mechanically counted, same discipline as every other _count above.
inline constexpr std::size_t gltfx_gfss_time_unit_count = [] {
    std::size_t count = 0;
#define GLINTFX_GFSS_TIME_UNIT_COUNT_ONE(name) ++count;
    GLINTFX_GFSS_TIME_UNIT_LIST(GLINTFX_GFSS_TIME_UNIT_COUNT_ONE)
#undef GLINTFX_GFSS_TIME_UNIT_COUNT_ONE
    return count;
}();

#undef GLINTFX_GFSS_TIME_UNIT_LIST

// Returns the IDENTIFIER of `unit` (e.g. "frames") - defined in
// value_kind.cpp, same table/static_assert technique as every other
// _name() function above.
[[nodiscard]] GLINTFX_API std::string_view
gltfx_gfss_time_unit_name(gltfx_gfss_time_unit unit) noexcept;

// A number WITH a time unit - the payload of gltfx_gfss_value::
// duration below (named `duration`, not `time`, to avoid colliding in
// a reader's head with <ctime>/POSIX `time`). Preserved as
// WRITTEN, same boundary as every other unit in this file: "1.5min" is
// NOT normalized to 90.0 s here.
struct gltfx_gfss_time {
    double magnitude = 0.0;
    gltfx_gfss_time_unit unit = gltfx_gfss_time_unit::ms;
};

// One decoded gfss value component - see this header's own top
// comment for why this is a flat aggregate, not a tagged union, and
// for the exact field that is meaningful per `kind`. Only the field
// matching `kind` is meaningful; the others hold their default value -
// the SAME "0/empty means never attached" convention glintfx already
// follows project-wide, read here as
// "not this value's own nature" rather than "never attached".
struct gltfx_gfss_value {
    gltfx_gfss_value_kind kind = gltfx_gfss_value_kind::keyword;

    // Valid iff kind == keyword. Raw ident lexeme (see this header's
    // own top comment on why the three universal keywords are not
    // special-cased here).
    std::string_view keyword_text;

    // Valid iff kind == number. A bare <number>, no unit attached
    // (flex-grow/flex-shrink's own domain).
    double number = 0.0;

    // Valid iff kind == integer. A bare <integer>, distinct from
    // `number` above by CSS Syntax Module Level 3's own 4.3.12 type
    // flag (a decimal point or an exponent marker makes it `number`
    // instead) - never reached by rounding/casting a decoded double,
    // always parsed as its own integer literal (value_parse.cpp's own
    // decode_integer_lexeme()).
    long long integer_value = 0;

    // Valid iff kind == length. A number WITH one of the 16 units
    // above.
    gltfx_gfss_length length{};

    // Valid iff kind == percentage. The RAW magnitude before the '%'
    // sign - "50%" decodes to 50.0, never 0.5 and never a
    // gltfx_gfss_length with an implied unit (a percentage does not
    // become a length while a sheet is read).
    // Resolving it into an absolute value against a parent box's own
    // size is the value resolver's job (its own declared boundary:
    // percentages cross it preserved, on their way to gfui), never this type's.
    double percentage = 0.0;

    // Valid iff kind == angle. A number WITH one of the 4 angle units
    // above (this header's own top comment, why angle and time are not
    // lengths: a SEPARATE type
    // from length, never sharing its enum or its struct).
    gltfx_gfss_angle angle{};

    // Valid iff kind == time. A number WITH one of the 6 time units
    // above - see gltfx_gfss_time's own comment for the field's name.
    //
    // `frames` IS A DURATION ALIAS, NOT "ONE REAL FRAME OF THIS
    // MONITOR". The intended meaning, which the value resolver is to
    // apply and nothing in the framework applies yet: the reference is
    // 60 Hz, so asking for 3 lasts 50 ms, and on a 144 Hz monitor the
    // resolver is to duplicate a frame where needed so that it still
    // lasts the same 50 ms. That is: "3
    // frames" names a FIXED duration - 3/60 s, 50 ms - against a 60 Hz
    // REFERENCE, and that duration is IDENTICAL on every monitor BY
    // CONSTRUCTION, never by measurement: this layer stores the
    // written magnitude and does no monitor-dependent arithmetic at
    // all, so there is nothing for a monitor's own refresh rate to
    // change. The number of ACTUAL frames a 144 Hz monitor spends
    // realizing it (7, with one duplicated) is a rendering-loop
    // concern, computed nowhere near this file. THIS LAYER DOES NOT
    // DO THAT ARITHMETIC:
    // a `gltfx_gfss_value` with kind == time and unit == frames stores
    // the magnitude EXACTLY as written (duration.magnitude == 3.0 for
    // "3frames", never 50.0) - the SAME "preserved as written, no
    // resolution at parse time" rule this file already applies to
    // every other unit in every other nature. Converting the fixed
    // 60 Hz reference into nanoseconds (or into an actual frame count
    // for a given monitor) is the value resolver's job, still to be
    // written - never this field's.
    gltfx_gfss_time duration{};
};

// LAYOUT ASSERT: the static_assert right below proves, at
// every build on every platform, the "trivially copyable... safe to
// pass and return by value across the .so/.dll boundary" claim this
// struct's own header comment above makes - a claim that was once
// stated but never checked by the compiler.
// std::is_trivially_copyable_v is exactly what that
// prose promises (a bitwise copy is a valid copy, no special member
// runs, so the SAME bytes mean the SAME value on either side of the
// boundary regardless of which compiler built which side) - a future
// field added to this flat aggregate that accidentally drags in a
// non-trivial special member (a std::string instead of std::
// string_view, say) fails to COMPILE here instead of silently
// breaking that promise.
static_assert(std::is_trivially_copyable_v<gltfx_gfss_value>,
              "gltfx_gfss_value must stay trivially copyable - this struct's own header comment "
              "promises it is safe to pass and return by value across the .so/.dll boundary, and "
              "that promise only holds while every member stays trivially copyable too");

} // namespace glintfx::style
