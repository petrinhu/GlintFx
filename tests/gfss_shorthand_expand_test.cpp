// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include <glintfx/core/color.hpp>
#include <glintfx/gfss/property.hpp>
#include <glintfx/gfss/token.hpp>
#include <glintfx/gfss/tokenizer.hpp>
#include <glintfx/gfss/value.hpp>

#include "gfss/declaration_ast.hpp"
#include "gfss/declaration_list_parse.hpp"
#include "gfss/diagnostic_vocabulary.hpp"
#include "gfss/property_table.hpp"
#include "gfss/shorthand_expand.hpp"
#include "gfss/shorthand_longhand_table.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_shorthand_expand_test.cpp - GFSS-SHORTHAND (TODO.md wave W6,
// GODS_LAWS.md GL-20/GL-40, docs/plano-w6-folha-de-estilo.md S-3): the
// TDD red/green witness for the eleven accepted shorthands' own
// expansion (shorthand_longhand_table.hpp, shorthand_component_split.
// hpp, shorthand_four_sides.hpp and its four siblings, shorthand_expand.
// hpp) - built on top of GFSS-DECL-PARSE's own declaration pipeline
// (declaration_list_parse.hpp). tests/gfss_declaration_parse_test.cpp's
// own no_is_shorthand_declaration_survives_parse_declaration_list is the
// sibling block-level invariant this file does not repeat.

namespace {

using namespace glintfx::style;
using namespace glintfx::style::detail;

[[nodiscard]] declaration_list_parse_result parse(std::string_view source) {
    return parse_declaration_list(gltfx_gfss_cursor{.source = source});
}

} // namespace

// === structural: the table itself =======================================

GLINTFX_TEST(eleven_shorthands_map_to_a_family_and_a_closed_longhand_list) {
    static_assert(k_shorthand_longhand_table.size() == 11,
                  "GODS_LAWS.md GL-40: eleven shorthand rows, shorthand_name_vocabulary.hpp");

    struct expectation {
        std::string_view name;
        shorthand_family family = shorthand_family::four_sides;
        std::uint8_t longhand_count = 0;
    };
    static constexpr std::array<expectation, 11> k_expected{{
        {"margin", shorthand_family::four_sides, 4},
        {"padding", shorthand_family::four_sides, 4},
        {"border-width", shorthand_family::four_sides, 4},
        {"border-style", shorthand_family::four_sides, 4},
        {"border-color", shorthand_family::four_sides, 4},
        {"border-radius", shorthand_family::four_corners, 4},
        {"gap", shorthand_family::axis_pair, 2},
        {"overflow", shorthand_family::axis_pair, 2},
        {"border", shorthand_family::border_parts, 12},
        {"outline", shorthand_family::border_parts, 3},
        {"flex-flow", shorthand_family::flex_flow, 2},
    }};

    int checked = 0;
    for (const expectation &e : k_expected) {
        const shorthand_longhand_entry *entry = find_shorthand_longhand_entry(e.name);
        GLINTFX_CHECK(entry != nullptr);
        GLINTFX_CHECK(entry->family == e.family);
        GLINTFX_CHECK(entry->longhand_count == e.longhand_count);
        ++checked;
    }
    std::println("eleven_shorthands_map_to_a_family_and_a_closed_longhand_list: {} row(s) checked",
                 checked);
    GLINTFX_CHECK(checked == 11);
}

// GODS_LAWS.md L-36/GL-40, finding #1 of the 16/09/2026 adversarial
// review (wave W6, batch 2): expand_shorthand() can no longer
// dereference find_shorthand_longhand_entry() blindly - a name that
// matches no table row (something that can only happen today if a
// caller passes a shorthand_name outside k_shorthand_names, since
// shorthand_longhand_table.hpp's own every_vocabulary_shorthand_has_a_
// table_row() static_assert proves the whole vocabulary by
// construction) has to become a DECLARED outcome - a diagnosed refusal
// - never UB. This test proves that outcome directly, without going
// through parse_declaration_list() (which never builds a shorthand_name
// outside the vocabulary), by calling expand_shorthand() with a made-up
// name.
GLINTFX_TEST(expand_shorthand_of_an_unknown_name_is_a_declared_refusal_never_a_dereference) {
    gfss_declaration shorthand;
    shorthand.is_shorthand = true;
    shorthand.shorthand_name = "not-one-of-the-eleven-accepted-names";
    shorthand.important = false;
    shorthand.raw_tokens = {};

    const shorthand_expand_result result = expand_shorthand(shorthand);
    GLINTFX_CHECK(!result.ok);
    GLINTFX_CHECK(result.longhands.empty());
    GLINTFX_CHECK(result.diagnostic.expected == k_expected_internal_shorthand_table_defect);
}

// === S-3's own closed matrix: 11 shorthands x {no !important, with} x
// {alone, preceded by an explicit longhand, followed by one} = 66 =======

GLINTFX_TEST(shorthand_expansion_matrix_eleven_by_important_by_position) {
    struct row {
        std::string_view name;
        std::string_view value_text;   // valid for every longhand of the family, 1-value form
        std::string_view marker_value; // valid for entry.longhands[0] alone, written directly
    };
    static constexpr std::array<row, 11> k_rows{{
        {"margin", "1px", "9px"},
        {"padding", "1px", "9px"},
        {"border-width", "1px", "9px"},
        {"border-style", "solid", "none"},
        {"border-color", "red", "blue"},
        {"border-radius", "1px", "9px"},
        {"gap", "1px", "9px"},
        {"overflow", "hidden", "visible"},
        {"border", "solid", "9px"},
        {"outline", "solid", "9px"},
        {"flex-flow", "row", "column"},
    }};

    int cells_checked = 0;
    for (const row &r : k_rows) {
        const shorthand_longhand_entry *entry = find_shorthand_longhand_entry(r.name);
        GLINTFX_CHECK(entry != nullptr);
        const property_entry *marker_property = find_property_entry(entry->longhands[0]);
        GLINTFX_CHECK(marker_property != nullptr);

        for (const bool important : {false, true}) {
            const std::string_view suffix = important ? " !important" : "";

            // sozinho
            {
                const std::string source = std::string(r.name) + ": " + std::string(r.value_text) +
                                           std::string(suffix) + ";";
                const declaration_list_parse_result result = parse(source);
                GLINTFX_CHECK(result.declarations.size() == entry->longhand_count);
                for (std::uint8_t i = 0; i < entry->longhand_count; ++i) {
                    GLINTFX_CHECK(result.declarations[i].property == entry->longhands[i]);
                    GLINTFX_CHECK(result.declarations[i].is_shorthand == false);
                    GLINTFX_CHECK(result.declarations[i].important == important);
                }
                ++cells_checked;
            }

            // precedido pelo longhand explicito - a expansao entra DEPOIS
            // do marcador, no indice do atalho (D-W6-3)
            {
                const std::string source = std::string(marker_property->sheet_name) + ": " +
                                           std::string(r.marker_value) + "; " +
                                           std::string(r.name) + ": " + std::string(r.value_text) +
                                           std::string(suffix) + ";";
                const declaration_list_parse_result result = parse(source);
                GLINTFX_CHECK(result.declarations.size() ==
                              static_cast<std::size_t>(entry->longhand_count) + 1);
                GLINTFX_CHECK(result.declarations[0].property == entry->longhands[0]);
                GLINTFX_CHECK(result.declarations[0].important == false);
                for (std::uint8_t i = 0; i < entry->longhand_count; ++i) {
                    GLINTFX_CHECK(result.declarations[i + 1].property == entry->longhands[i]);
                    GLINTFX_CHECK(result.declarations[i + 1].important == important);
                }
                ++cells_checked;
            }

            // seguido pelo longhand explicito - a expansao entra ANTES do
            // marcador, no indice do atalho (D-W6-3)
            {
                const std::string source = std::string(r.name) + ": " + std::string(r.value_text) +
                                           std::string(suffix) + "; " +
                                           std::string(marker_property->sheet_name) + ": " +
                                           std::string(r.marker_value) + ";";
                const declaration_list_parse_result result = parse(source);
                GLINTFX_CHECK(result.declarations.size() ==
                              static_cast<std::size_t>(entry->longhand_count) + 1);
                for (std::uint8_t i = 0; i < entry->longhand_count; ++i) {
                    GLINTFX_CHECK(result.declarations[i].property == entry->longhands[i]);
                    GLINTFX_CHECK(result.declarations[i].important == important);
                }
                GLINTFX_CHECK(result.declarations[entry->longhand_count].property ==
                              entry->longhands[0]);
                GLINTFX_CHECK(result.declarations[entry->longhand_count].important == false);
                ++cells_checked;
            }
        }
    }

    std::println("shorthand_expansion_matrix_eleven_by_important_by_position: {} cell(s) checked "
                 "(expected 66)",
                 cells_checked);
    GLINTFX_CHECK(cells_checked == 66);
}

// === shorthand_four_sides: 1/2/3/4-value distribution ===================

GLINTFX_TEST(four_sides_distribution_from_one_to_four_values) {
    struct case_row {
        std::string_view value_text;
        std::array<double, 4> expected_trbl{}; // top, right, bottom, left
    };
    static constexpr std::array<case_row, 4> k_cases{{
        {"1px", {1.0, 1.0, 1.0, 1.0}},
        {"1px 2px", {1.0, 2.0, 1.0, 2.0}},
        {"1px 2px 3px", {1.0, 2.0, 3.0, 2.0}},
        {"1px 2px 3px 4px", {1.0, 2.0, 3.0, 4.0}},
    }};

    int checked = 0;
    for (const case_row &c : k_cases) {
        const declaration_list_parse_result result =
            parse(std::string("margin: ") + std::string(c.value_text) + ";");
        GLINTFX_CHECK(result.declarations.size() == 4);
        for (std::size_t i = 0; i < 4; ++i) {
            GLINTFX_CHECK(result.declarations[i].form == gfss_declaration_value_form::values);
            GLINTFX_CHECK(result.declarations[i].values.size() == 1);
            GLINTFX_CHECK(result.declarations[i].values[0].kind == gltfx_gfss_value_kind::length);
            GLINTFX_CHECK(result.declarations[i].values[0].length.magnitude == c.expected_trbl[i]);
        }
        ++checked;
    }
    std::println("four_sides_distribution_from_one_to_four_values: {} case(s) checked", checked);
    GLINTFX_CHECK(checked == 4);
}

GLINTFX_TEST(four_sides_five_values_is_refused) {
    const declaration_list_parse_result result = parse("margin: 1px 2px 3px 4px 5px;");
    GLINTFX_CHECK(result.declarations.empty());
    GLINTFX_CHECK(result.rejected.size() == 1);
    GLINTFX_CHECK(result.rejected[0].expected == k_expected_one_to_four_side_values);
    GLINTFX_CHECK(!result.rejected[0].detail.empty());
}

// === shorthand_four_corners: TL/TR/BR/BL distribution, and D-W6-9's own
// slash refusal, in both written forms =====================================

GLINTFX_TEST(border_radius_corner_distribution_from_one_to_four_values) {
    struct case_row {
        std::string_view value_text;
        std::array<double, 4> expected_tl_tr_br_bl{};
    };
    static constexpr std::array<case_row, 4> k_cases{{
        {"1px", {1.0, 1.0, 1.0, 1.0}},
        {"1px 2px", {1.0, 2.0, 1.0, 2.0}},     // (TL+BR)=1px, (TR+BL)=2px
        {"1px 2px 3px", {1.0, 2.0, 3.0, 2.0}}, // TL=1px, (TR+BL)=2px, BR=3px
        {"1px 2px 3px 4px", {1.0, 2.0, 3.0, 4.0}},
    }};

    int checked = 0;
    for (const case_row &c : k_cases) {
        const declaration_list_parse_result result =
            parse(std::string("border-radius: ") + std::string(c.value_text) + ";");
        GLINTFX_CHECK(result.declarations.size() == 4);
        for (std::size_t i = 0; i < 4; ++i) {
            GLINTFX_CHECK(result.declarations[i].values[0].length.magnitude ==
                          c.expected_tl_tr_br_bl[i]);
        }
        ++checked;
    }
    std::println("border_radius_corner_distribution_from_one_to_four_values: {} case(s) checked",
                 checked);
    GLINTFX_CHECK(checked == 4);
}

GLINTFX_TEST(border_radius_slash_is_refused_in_both_written_forms) {
    const declaration_list_parse_result spaced = parse("border-radius: 10px / 5px;");
    GLINTFX_CHECK(spaced.declarations.empty());
    GLINTFX_CHECK(spaced.rejected.size() == 1);
    GLINTFX_CHECK(spaced.rejected[0].expected == k_expected_corner_radius_without_slash);

    const declaration_list_parse_result tight = parse("border-radius: 10px/5px;");
    GLINTFX_CHECK(tight.declarations.empty());
    GLINTFX_CHECK(tight.rejected.size() == 1);
    GLINTFX_CHECK(tight.rejected[0].expected == k_expected_corner_radius_without_slash);
}

// === shorthand_axis_pair: gap and overflow ==============================

GLINTFX_TEST(axis_pair_distribution_from_one_to_two_values) {
    const declaration_list_parse_result one = parse("gap: 1px;");
    GLINTFX_CHECK(one.declarations.size() == 2);
    GLINTFX_CHECK(one.declarations[0].values[0].length.magnitude == 1.0);
    GLINTFX_CHECK(one.declarations[1].values[0].length.magnitude == 1.0);

    const declaration_list_parse_result two = parse("gap: 1px 2px;");
    GLINTFX_CHECK(two.declarations.size() == 2);
    GLINTFX_CHECK(two.declarations[0].values[0].length.magnitude == 1.0);
    GLINTFX_CHECK(two.declarations[1].values[0].length.magnitude == 2.0);

    const declaration_list_parse_result overflow_two = parse("overflow: hidden visible;");
    GLINTFX_CHECK(overflow_two.declarations.size() == 2);
    GLINTFX_CHECK(overflow_two.declarations[0].property == gltfx_gfss_property::overflow_x);
    GLINTFX_CHECK(overflow_two.declarations[1].property == gltfx_gfss_property::overflow_y);
}

GLINTFX_TEST(axis_pair_three_values_is_refused) {
    const declaration_list_parse_result result = parse("gap: 1px 2px 3px;");
    GLINTFX_CHECK(result.declarations.empty());
    GLINTFX_CHECK(result.rejected.size() == 1);
    GLINTFX_CHECK(result.rejected[0].expected == k_expected_one_or_two_axis_values);
}

// === shorthand_border_parts: free order, each type at most once, and
// the omitted-part-resets-to-registry-initial invariant (D-W6-4) ========

GLINTFX_TEST(border_and_outline_classify_components_in_any_order) {
    const declaration_list_parse_result border = parse("border: red solid 2px;");
    GLINTFX_CHECK(border.declarations.size() == 12);
    for (std::size_t i = 0; i < 4; ++i) {
        GLINTFX_CHECK(border.declarations[i].values[0].length.magnitude == 2.0); // width
    }
    for (std::size_t i = 4; i < 8; ++i) {
        GLINTFX_CHECK(border.declarations[i].values[0].keyword_text == "solid"); // style
    }
    for (std::size_t i = 8; i < 12; ++i) {
        GLINTFX_CHECK(border.declarations[i].form == gfss_declaration_value_form::color);
        GLINTFX_CHECK(border.declarations[i].color.red == 1.0F); // red
        GLINTFX_CHECK(border.declarations[i].color.green == 0.0F);
        GLINTFX_CHECK(border.declarations[i].color.blue == 0.0F);
    }

    const declaration_list_parse_result outline = parse("outline: solid 2px red;");
    GLINTFX_CHECK(outline.declarations.size() == 3);
    GLINTFX_CHECK(outline.declarations[0].values[0].length.magnitude == 2.0);
    GLINTFX_CHECK(outline.declarations[1].values[0].keyword_text == "solid");
    GLINTFX_CHECK(outline.declarations[2].color.red == 1.0F);
}

GLINTFX_TEST(border_part_omitted_resets_to_the_registry_initial) {
    // Only style given - width/color fall back to the registry's own
    // initial (D-W6-4): "medium" (width), resolved black (color).
    const declaration_list_parse_result result = parse("border: solid;");
    GLINTFX_CHECK(result.declarations.size() == 12);
    for (std::size_t i = 0; i < 4; ++i) {
        GLINTFX_CHECK(result.declarations[i].values[0].kind == gltfx_gfss_value_kind::keyword);
        GLINTFX_CHECK(result.declarations[i].values[0].keyword_text == "medium");
    }
    for (std::size_t i = 8; i < 12; ++i) {
        GLINTFX_CHECK(result.declarations[i].form == gfss_declaration_value_form::color);
        GLINTFX_CHECK(result.declarations[i].color.red == 0.0F);
        GLINTFX_CHECK(result.declarations[i].color.green == 0.0F);
        GLINTFX_CHECK(result.declarations[i].color.blue == 0.0F);
        GLINTFX_CHECK(result.declarations[i].color.alpha == 1.0F);
    }
}

GLINTFX_TEST(border_duplicate_part_type_is_refused) {
    const declaration_list_parse_result duplicate_style = parse("outline: solid none;");
    GLINTFX_CHECK(duplicate_style.declarations.empty());
    GLINTFX_CHECK(duplicate_style.rejected.size() == 1);
    GLINTFX_CHECK(duplicate_style.rejected[0].expected == k_expected_each_border_part_at_most_once);

    const declaration_list_parse_result duplicate_color = parse("outline: red blue;");
    GLINTFX_CHECK(duplicate_color.declarations.empty());
    GLINTFX_CHECK(duplicate_color.rejected.size() == 1);
    GLINTFX_CHECK(duplicate_color.rejected[0].expected == k_expected_each_border_part_at_most_once);
}

GLINTFX_TEST(border_part_unrecognized_word_is_refused) {
    const declaration_list_parse_result result = parse("outline: banana;");
    GLINTFX_CHECK(result.declarations.empty());
    GLINTFX_CHECK(result.rejected.size() == 1);
    GLINTFX_CHECK(result.rejected[0].expected == k_expected_border_part_width_style_or_color);
}

GLINTFX_TEST(border_part_four_components_is_refused) {
    const declaration_list_parse_result result = parse("outline: solid 2px red 3px;");
    GLINTFX_CHECK(result.declarations.empty());
    GLINTFX_CHECK(result.rejected.size() == 1);
    GLINTFX_CHECK(result.rejected[0].expected == k_expected_border_part_width_style_or_color);
}

// === shorthand_flex_flow: free order, one-word defaults the other =======

GLINTFX_TEST(flex_flow_accepts_either_order_and_defaults_the_missing_word) {
    const declaration_list_parse_result direction_first = parse("flex-flow: column wrap;");
    GLINTFX_CHECK(direction_first.declarations.size() == 2);
    GLINTFX_CHECK(direction_first.declarations[0].values[0].keyword_text == "column");
    GLINTFX_CHECK(direction_first.declarations[1].values[0].keyword_text == "wrap");

    const declaration_list_parse_result wrap_first = parse("flex-flow: wrap column;");
    GLINTFX_CHECK(wrap_first.declarations.size() == 2);
    GLINTFX_CHECK(wrap_first.declarations[0].values[0].keyword_text == "column");
    GLINTFX_CHECK(wrap_first.declarations[1].values[0].keyword_text == "wrap");

    // direction alone - wrap resets to the registry initial ("nowrap")
    const declaration_list_parse_result alone = parse("flex-flow: row;");
    GLINTFX_CHECK(alone.declarations.size() == 2);
    GLINTFX_CHECK(alone.declarations[0].values[0].keyword_text == "row");
    GLINTFX_CHECK(alone.declarations[1].values[0].keyword_text == "nowrap");
}

GLINTFX_TEST(flex_flow_unrecognized_word_is_refused) {
    const declaration_list_parse_result result = parse("flex-flow: banana;");
    GLINTFX_CHECK(result.declarations.empty());
    GLINTFX_CHECK(result.rejected.size() == 1);
    GLINTFX_CHECK(result.rejected[0].expected == k_expected_flex_direction_or_flex_wrap_word);
}

// === the three universal keywords, alone or mixed (D-DP-7's own
// precedent, applied here to the shorthand's own value) =================

GLINTFX_TEST(shorthand_universal_keyword_alone_expands_to_every_longhand) {
    const declaration_list_parse_result result = parse("margin: inherit;");
    GLINTFX_CHECK(result.declarations.size() == 4);
    for (const gfss_declaration &declaration : result.declarations) {
        GLINTFX_CHECK(declaration.form == gfss_declaration_value_form::universal_keyword);
        GLINTFX_CHECK(declaration.universal == gfss_universal_keyword::inherit_keyword);
    }
}

GLINTFX_TEST(shorthand_universal_keyword_mixed_with_other_tokens_is_refused) {
    const declaration_list_parse_result result = parse("margin: inherit 1px;");
    GLINTFX_CHECK(result.declarations.empty());
    GLINTFX_CHECK(result.rejected.size() == 1);
    GLINTFX_CHECK(result.rejected[0].expected == k_expected_universal_keyword_alone);
}

// === a component that hides whitespace of its own (a function call)
// stays ONE component, never split by the comma/space inside it =========

GLINTFX_TEST(a_function_call_component_is_never_split_by_its_own_internal_whitespace) {
    const declaration_list_parse_result result = parse("border-color: rgb(255, 0, 0);");
    GLINTFX_CHECK(result.declarations.size() == 4);
    for (const gfss_declaration &declaration : result.declarations) {
        GLINTFX_CHECK(declaration.form == gfss_declaration_value_form::color);
        GLINTFX_CHECK(declaration.color.red == 1.0F);
        GLINTFX_CHECK(declaration.color.green == 0.0F);
        GLINTFX_CHECK(declaration.color.blue == 0.0F);
    }
}

// === GFSS-SHORTHAND-IDENTITY (W9-I GUARDAS, D-WP1-0125) =================
// The eleven shorthands, by the IDENTITY of each longhand - which property
// receives which value - and never by the value alone. The oracle is the
// CSS order, typed here by hand from the specifications (CSS Box Model:
// margin, padding and the three border-* sub-shorthands run top, right,
// bottom, left; CSS Backgrounds and Borders: border-radius runs top-left,
// top-right, bottom-right, bottom-left; CSS Box Alignment: gap is row then
// column; CSS Overflow: overflow is x then y; CSS Backgrounds and Borders
// and CSS Flexbox: border, outline and flex-flow are free order, so their
// components are matched by name). The table of shorthand_longhand_table.
// hpp is NEVER read to build an expectation: an oracle read from the table
// proves that the table agrees with itself (memoria feedback_teste_copiado
// _da_implementacao).
//
// Each position uses a value distinct from its neighbours wherever the
// keyword alphabet allows it: 1px..4px for the four-value families, four
// named colours for border-color. border-style has only two keywords in
// keyword_kind.cpp today ("solid", "none"), so its positional row cannot be
// injective over four sides; it is written "solid none none solid", which
// still tells apart top from right and from bottom.

namespace {

enum class expected_value_kind : std::uint8_t { length, keyword, color };

// One longhand the expansion must produce: its sheet name and the value
// the CSS order gives it.
struct expected_longhand {
    std::string_view sheet_name;
    expected_value_kind kind = expected_value_kind::length;
    double magnitude = 0.0;     // kind == length
    std::string_view keyword{}; // kind == keyword
    float red = 0.0F;           // kind == color
    float green = 0.0F;
    float blue = 0.0F;
    float alpha = 1.0F;
};

[[nodiscard]] expected_longhand expect_length(std::string_view name, double px) {
    return expected_longhand{
        .sheet_name = name, .kind = expected_value_kind::length, .magnitude = px};
}

[[nodiscard]] expected_longhand expect_keyword(std::string_view name, std::string_view word) {
    return expected_longhand{
        .sheet_name = name, .kind = expected_value_kind::keyword, .keyword = word};
}

[[nodiscard]] expected_longhand expect_color(std::string_view name, float r, float g, float b) {
    return expected_longhand{
        .sheet_name = name, .kind = expected_value_kind::color, .red = r, .green = g, .blue = b};
}

// The sheet name of the property a declaration carries, read from the
// property registry (the same table the parser reads, which is fine here:
// the registry is the NAME oracle only; the NAME itself is the hand-typed
// CSS spelling in each row below, compared with it).
[[nodiscard]] std::string_view sheet_name_of(const gfss_declaration &declaration) {
    const property_entry *entry = find_property_entry(declaration.property);
    return entry == nullptr ? std::string_view{} : entry->sheet_name;
}

[[nodiscard]] bool value_matches(const gfss_declaration &declaration,
                                 const expected_longhand &expected) {
    switch (expected.kind) {
    case expected_value_kind::length:
        return declaration.values.size() == 1 &&
               declaration.values[0].kind == gltfx_gfss_value_kind::length &&
               declaration.values[0].length.magnitude == expected.magnitude;
    case expected_value_kind::keyword:
        return declaration.values.size() == 1 &&
               declaration.values[0].kind == gltfx_gfss_value_kind::keyword &&
               declaration.values[0].keyword_text == expected.keyword;
    case expected_value_kind::color:
        return declaration.form == gfss_declaration_value_form::color &&
               declaration.color.red == expected.red && declaration.color.green == expected.green &&
               declaration.color.blue == expected.blue && declaration.color.alpha == expected.alpha;
    }
    return false;
}

struct identity_row {
    std::string_view name;
    std::string_view value_text;
    // true: the output order IS the CSS order, checked position by position.
    // false: the order is free by spec, so each expected longhand is found
    // by name and must appear exactly once.
    bool positional = true;
    std::vector<expected_longhand> expected;
};

} // namespace

GLINTFX_TEST(each_of_the_eleven_shorthands_sets_every_longhand_by_identity_not_by_value) {
    const std::vector<identity_row> k_rows{
        // Box Model: top, right, bottom, left.
        {"margin",
         "1px 2px 3px 4px",
         true,
         {expect_length("margin-top", 1.0), expect_length("margin-right", 2.0),
          expect_length("margin-bottom", 3.0), expect_length("margin-left", 4.0)}},
        {"padding",
         "1px 2px 3px 4px",
         true,
         {expect_length("padding-top", 1.0), expect_length("padding-right", 2.0),
          expect_length("padding-bottom", 3.0), expect_length("padding-left", 4.0)}},
        {"border-width",
         "1px 2px 3px 4px",
         true,
         {expect_length("border-top-width", 1.0), expect_length("border-right-width", 2.0),
          expect_length("border-bottom-width", 3.0), expect_length("border-left-width", 4.0)}},
        // Two keywords only (keyword_kind.cpp: "solid", "none"; "hidden" is
        // not a border-style keyword in this table). Two value texts for the
        // same shorthand give every side a unique pair: top (solid,solid),
        // right (solid,none), bottom (none,solid), left (none,none).
        {"border-style",
         "solid solid none none",
         true,
         {expect_keyword("border-top-style", "solid"),
          expect_keyword("border-right-style", "solid"),
          expect_keyword("border-bottom-style", "none"),
          expect_keyword("border-left-style", "none")}},
        {"border-style",
         "solid none solid none",
         true,
         {expect_keyword("border-top-style", "solid"), expect_keyword("border-right-style", "none"),
          expect_keyword("border-bottom-style", "solid"),
          expect_keyword("border-left-style", "none")}},
        {"border-color",
         "red blue yellow white",
         true,
         {expect_color("border-top-color", 1.0F, 0.0F, 0.0F),
          expect_color("border-right-color", 0.0F, 0.0F, 1.0F),
          expect_color("border-bottom-color", 1.0F, 1.0F, 0.0F),
          expect_color("border-left-color", 1.0F, 1.0F, 1.0F)}},
        // Backgrounds and Borders: top-left, top-right, bottom-right, bottom-left.
        {"border-radius",
         "1px 2px 3px 4px",
         true,
         {expect_length("border-top-left-radius", 1.0),
          expect_length("border-top-right-radius", 2.0),
          expect_length("border-bottom-right-radius", 3.0),
          expect_length("border-bottom-left-radius", 4.0)}},
        // Box Alignment: row, then column.
        {"gap", "1px 2px", true, {expect_length("row-gap", 1.0), expect_length("column-gap", 2.0)}},
        // Overflow: x, then y.
        {"overflow",
         "hidden visible",
         true,
         {expect_keyword("overflow-x", "hidden"), expect_keyword("overflow-y", "visible")}},
        // Free order by spec: matched by name. Each width, style and colour
        // component reaches all four sides of the border.
        {"border",
         "red solid 2px",
         false,
         {expect_length("border-top-width", 2.0), expect_length("border-right-width", 2.0),
          expect_length("border-bottom-width", 2.0), expect_length("border-left-width", 2.0),
          expect_keyword("border-top-style", "solid"),
          expect_keyword("border-right-style", "solid"),
          expect_keyword("border-bottom-style", "solid"),
          expect_keyword("border-left-style", "solid"),
          expect_color("border-top-color", 1.0F, 0.0F, 0.0F),
          expect_color("border-right-color", 1.0F, 0.0F, 0.0F),
          expect_color("border-bottom-color", 1.0F, 0.0F, 0.0F),
          expect_color("border-left-color", 1.0F, 0.0F, 0.0F)}},
        {"outline",
         "solid 2px red",
         false,
         {expect_length("outline-width", 2.0), expect_keyword("outline-style", "solid"),
          expect_color("outline-color", 1.0F, 0.0F, 0.0F)}},
        {"flex-flow",
         "column wrap",
         false,
         {expect_keyword("flex-direction", "column"), expect_keyword("flex-wrap", "wrap")}},
    };

    // Two rows may name the same shorthand (border-style has two value pairs);
    // the count is of DISTINCT shorthand names.
    std::vector<std::string_view> names_seen;
    for (const identity_row &row : k_rows) {
        const shorthand_longhand_entry *entry = find_shorthand_longhand_entry(row.name);
        GLINTFX_CHECK(entry != nullptr);
        // The expectation must be the whole family, never a subset of it.
        GLINTFX_CHECK(entry != nullptr && row.expected.size() == entry->longhand_count);

        // The source text must outlive the parse: declarations keep views into
        // it (keyword_text), so a temporary here would dangle.
        const std::string source = std::string(row.name) + ": " + std::string(row.value_text) + ";";
        const declaration_list_parse_result result = parse(source);
        GLINTFX_CHECK(result.declarations.size() == row.expected.size());

        if (row.positional) {
            const std::size_t n = std::min(result.declarations.size(), row.expected.size());
            for (std::size_t i = 0; i < n; ++i) {
                GLINTFX_CHECK(sheet_name_of(result.declarations[i]) == row.expected[i].sheet_name);
                GLINTFX_CHECK(value_matches(result.declarations[i], row.expected[i]));
            }
        } else {
            for (const expected_longhand &expected : row.expected) {
                int occurrences = 0;
                for (const gfss_declaration &declaration : result.declarations) {
                    if (sheet_name_of(declaration) == expected.sheet_name) {
                        ++occurrences;
                        GLINTFX_CHECK(value_matches(declaration, expected));
                    }
                }
                GLINTFX_CHECK(occurrences == 1);
            }
        }
        if (std::find(names_seen.begin(), names_seen.end(), row.name) == names_seen.end()) {
            names_seen.push_back(row.name);
        }
    }
    const int checked = static_cast<int>(names_seen.size());

    // GODS_LAWS.md GL-40: the count is printed and compared, zero is a
    // floor violation. The vocabulary fixes the total at eleven.
    std::println("each_of_the_eleven_shorthands_sets_every_longhand_by_identity_not_by_value: "
                 "{} atalho(s) conferido(s) por identidade",
                 checked);
    GLINTFX_CHECK(checked > 0);
    GLINTFX_CHECK(checked == static_cast<int>(k_shorthand_name_count));
    GLINTFX_CHECK(checked == 11);
}
