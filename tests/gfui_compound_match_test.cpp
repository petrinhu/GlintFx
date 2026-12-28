// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/gfui/node_view.hpp>

#include "fake/fake_arena_tree.hpp"
#include "fake/fake_counting_tree.hpp"
#include "gfss/selector_ast.hpp"
#include "gfss/selector_parse.hpp"
#include "gfss/selector_pseudo_vocabulary.hpp"
#include "gfui/compound_match.hpp"
#include "gfui/state_pseudo_class_table.hpp"
#include "gfui/structural_match.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfui_compound_match_test.cpp - GFSS-MATCH-SIMPLE (TODO.md, GODS_
// LAWS.md GL-20/GL-40; /var/tmp/glintfx-plan/gfss-match-simple-plano.md
// SS6): TDD red/green witness for glintfx::gfui::detail::state_bit_
// for_pseudo_class() (fatia B) and glintfx::gfui::detail::match_
// compound() (fatias C/D/E) - see compound_match.hpp's own header
// comment for the algorithm and compound_match.cpp's own comments for
// the cost/order rationale each case below proves.
//
// FATIA B (state_pseudo_class_table_answers_the_five_names_...): the
// five-row table alone, no node, no parser.
//
// FATIA C (match_compound_species_matrix_case_state_and_deferral): id/
// tag/state/universal/case/deferral over a fake_arena tree, real gfss
// selector TEXT parsed through selector_parse.hpp - never an AST built
// by hand, so the case proves the parser-to-matcher chain, not just
// the matcher in isolation.
//
// DEFERRAL SET SHRUNK TWICE SINCE THIS FILE FIRST SHIPPED (GFSS-MATCH-
// ATTR and GFSS-MATCH-STRUCT, both TODO.md wave W5): the seven
// structural simple pseudo-classes and the four An+B functional ones
// are OWNED now (compound_match.hpp's own updated header comment) -
// this file's own deferral loops below only exercise the two simple
// names (:placeholder-shown, :scope) and the one functional name
// ("not") still left unowned. The structural evaluators themselves,
// argument content included, are gfui_match_struct_test.cpp's own job,
// not duplicated here - this file stays about compound ASSEMBLY
// (id/state/tag/classes/deferral), never about a single structural
// question's own correctness.
//
// FATIA D (match_compound_classes_bitmask_repetition_stop_and_
// fallback): the class-enumeration half in isolation - repetition
// tolerance, early stop, and the 64-requirement fallback boundary.
//
// FATIA E (match_compound_call_order_and_short_circuit_over_counting_
// tree): the D-MS-7 call order (id -> state -> tag -> classes) proved
// by COUNTING calls to a real gltfx_node_facts table, never by reading
// the source.

namespace {

// Parses `text` as exactly one selector with no combinator and returns
// its head compound. GLINTFX_CHECK-fails (unwinds the calling case) if
// `text` fails to parse, holds more than one comma-separated selector,
// or carries a combinator - none of the cases below need any of that.
//
// LIFETIME (plano's own risk #2): the returned compound's own std::
// string_view fields point INTO `text`. Every call site below passes
// either a string literal (static storage, always safe) or a local
// std::string held in a variable that outlives the match_compound()
// call using the result - never a temporary.
[[nodiscard]] glintfx::style::detail::gfss_compound_selector
parse_one_compound(std::string_view text) {
    const glintfx::style::detail::selector_parse_result result =
        glintfx::style::detail::parse_selector_list(text);
    GLINTFX_CHECK(result.ok);
    GLINTFX_CHECK_EQ(result.value.selectors.size(), static_cast<std::size_t>(1));
    GLINTFX_CHECK(result.value.selectors[0].rest.empty());
    return result.value.selectors[0].head;
}

} // namespace

// --- fatia B: the state pseudo-class name table, no node involved ---

GLINTFX_TEST(state_pseudo_class_table_answers_the_five_names_case_insensitively_and_nothing_else) {
    using glintfx::gfui::gltfx_node_state;
    using glintfx::gfui::detail::k_state_pseudo_class_table;
    using glintfx::gfui::detail::state_bit_for_pseudo_class;

    std::printf("gfui_compound_match_test: k_state_pseudo_class_table has %zu rows "
                "(gltfx_node_state_count = %zu)\n",
                k_state_pseudo_class_table.size(), glintfx::gfui::gltfx_node_state_count);
    std::printf("SCANCOUNT gfui_compound_match_test.state_pseudo_class_table_rows=%zu\n",
                k_state_pseudo_class_table.size());
    std::printf("SCANCOUNT gfui_compound_match_test.node_state_count=%zu\n",
                glintfx::gfui::gltfx_node_state_count);
    GLINTFX_CHECK_EQ(k_state_pseudo_class_table.size(), glintfx::gfui::gltfx_node_state_count);

    // Default member initializers, not a user-declared constructor -
    // the same cppcheck uninitMemberVarNoCtor fix named_colors.hpp's
    // own named_color_entry already applies, so aggregate init at
    // every row below still sets every field.
    struct sample {
        std::string_view name;
        gltfx_node_state expected = gltfx_node_state::none;
    };
    // Enumerated whole (GODS_LAWS.md L-17: small closed space, never a
    // sample): all five exact spellings, then all five uppercase.
    constexpr std::array<sample, 5> exact_samples{{
        {"hover", gltfx_node_state::hover},
        {"active", gltfx_node_state::active},
        {"focus", gltfx_node_state::focus},
        {"focus-visible", gltfx_node_state::focus_visible},
        {"checked", gltfx_node_state::checked},
    }};
    constexpr std::array<sample, 5> uppercase_samples{{
        {"HOVER", gltfx_node_state::hover},
        {"ACTIVE", gltfx_node_state::active},
        {"FOCUS", gltfx_node_state::focus},
        {"FOCUS-VISIBLE", gltfx_node_state::focus_visible},
        {"CHECKED", gltfx_node_state::checked},
    }};
    for (const sample &s : exact_samples) {
        const std::optional<gltfx_node_state> bit = state_bit_for_pseudo_class(s.name);
        GLINTFX_CHECK(bit.has_value());
        GLINTFX_CHECK(*bit == s.expected);
    }
    for (const sample &s : uppercase_samples) {
        const std::optional<gltfx_node_state> bit = state_bit_for_pseudo_class(s.name);
        GLINTFX_CHECK(bit.has_value());
        GLINTFX_CHECK(*bit == s.expected);
    }
    // A structural name and a near-miss both answer nullopt, never a
    // default-constructed bit that could be mistaken for `none`.
    GLINTFX_CHECK(!state_bit_for_pseudo_class("first-child").has_value());
    GLINTFX_CHECK(!state_bit_for_pseudo_class("hove").has_value());
    std::printf("gfui_compound_match_test: 5 exact + 5 uppercase + 2 unknown state-pseudo-class "
                "samples checked\n");
}

// --- fatia C: id/tag/state/universal/case/deferral, real parsed text ---

GLINTFX_TEST(match_compound_species_matrix_case_state_and_deferral) {
    using glintfx::gfui::detail::match_compound;
    using glintfx::gfui::detail::match_verdict;
    using glintfx::test::fake_arena::arena;
    using glintfx::test::fake_arena::entry;
    using glintfx::test::fake_arena::k_no_index;
    using glintfx::test::fake_arena::view;

    arena tree;
    const std::size_t a_index = tree.add(entry{
        .tag = "a",
        .id = "one",
        .classes = {"alpha", "beta", "gamma"},
        .attributes = {{"disabled", ""}, {"data-x", "42"}},
        .state = glintfx::gfui::gltfx_node_state::none,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    // Bitmask enum by design - combining two named bits is the
    // ordinary case, the SAME known clang-analyzer false positive
    // gfui_node_view_test.cpp's own scenario already suppresses.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: see comment above
    const auto hover_and_focus = static_cast<glintfx::gfui::gltfx_node_state>(
        static_cast<std::uint8_t>(glintfx::gfui::gltfx_node_state::hover) |
        static_cast<std::uint8_t>(glintfx::gfui::gltfx_node_state::focus));
    const std::size_t b_index = tree.add(entry{
        .tag = "b",
        .id = "",
        .classes = {},
        .attributes = {},
        .state = hover_and_focus,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    const glintfx::gfui::gltfx_node_view node_a = view(tree, a_index);
    const glintfx::gfui::gltfx_node_view node_b = view(tree, b_index);

    // Closed species x outcome matrix (GODS_LAWS.md L-17): id, tag and
    // state, each x {present-and-equal, present-and-different,
    // absent-from-the-selector}, enumerated whole, count printed.
    struct matrix_case {
        std::string_view text;
        const glintfx::gfui::gltfx_node_view *node = nullptr;
        match_verdict expected = match_verdict::rejected;
    };
    const std::array<matrix_case, 9> matrix{{
        {"#one", &node_a, match_verdict::matched},
        {"#other", &node_a, match_verdict::rejected},
        {"a", &node_a, match_verdict::matched},
        {"a", &node_a, match_verdict::matched},
        {"b", &node_a, match_verdict::rejected},
        {"#one", &node_a, match_verdict::matched},
        {":hover", &node_b, match_verdict::matched},
        {":active", &node_b, match_verdict::rejected},
        {"b", &node_b, match_verdict::matched},
    }};
    std::printf("gfui_compound_match_test: %zu species-matrix cases (id/tag/state x present-equal/"
                "present-different/absent) checked\n",
                matrix.size());
    std::printf("SCANCOUNT gfui_compound_match_test.species_matrix_cases=%zu\n", matrix.size());
    for (const matrix_case &c : matrix) {
        const glintfx::style::detail::gfss_compound_selector compound = parse_one_compound(c.text);
        GLINTFX_CHECK(match_compound(compound, *c.node) == c.expected);
    }

    // Universal: matches unconditionally, alone or glued to a type.
    GLINTFX_CHECK(match_compound(parse_one_compound("*"), node_a) == match_verdict::matched);
    GLINTFX_CHECK(match_compound(parse_one_compound("*a"), node_a) == match_verdict::matched);
    GLINTFX_CHECK(match_compound(parse_one_compound("a*"), node_a) == match_verdict::matched);

    // Case policy (D-MS-4 tag/pseudo-class ASCII case-insensitive,
    // D-MS-5 class/id exact).
    GLINTFX_CHECK(match_compound(parse_one_compound("A"), node_a) == match_verdict::matched);
    GLINTFX_CHECK(match_compound(parse_one_compound("#One"), node_a) == match_verdict::rejected);
    GLINTFX_CHECK(match_compound(parse_one_compound(".Alpha"), node_a) == match_verdict::rejected);
    GLINTFX_CHECK(match_compound(parse_one_compound(":HOVER"), node_b) == match_verdict::matched);
    GLINTFX_CHECK(match_compound(parse_one_compound(":Focus-Visible"), node_b) ==
                  match_verdict::rejected);

    // Two state pseudo-classes in one compound fold into one mask.
    GLINTFX_CHECK(match_compound(parse_one_compound(":hover:focus"), node_b) ==
                  match_verdict::matched);
    GLINTFX_CHECK(match_compound(parse_one_compound(":hover:active"), node_b) ==
                  match_verdict::rejected);

    // id conflict never matches any node; a repeated EQUAL id is not a
    // conflict.
    GLINTFX_CHECK(match_compound(parse_one_compound("#a#b"), node_a) == match_verdict::rejected);
    GLINTFX_CHECK(match_compound(parse_one_compound("#one#one"), node_a) == match_verdict::matched);

    // Type conflict is the same shape as id conflict, one sibling
    // branch below in compound_match.cpp (note_type_selector's own
    // type_conflict): two DIFFERENT type selectors in one compound
    // never match any node, and a repeated EQUAL type (case-
    // insensitive, D-MS-4) is not a conflict. node_a's own type is
    // "a" (matrix above, "a" matches / "b" rejects).
    GLINTFX_CHECK(match_compound(parse_one_compound("a*b"), node_a) == match_verdict::rejected);
    GLINTFX_CHECK(match_compound(parse_one_compound("div*span"), node_a) ==
                  match_verdict::rejected);
    GLINTFX_CHECK(match_compound(parse_one_compound("a*a"), node_a) == match_verdict::matched);

    // Deferral: only the one simple pseudo-class still unowned
    // (:scope) - the five state ones settle via state_holds() (PASS 2
    // step 2), the seven structural ones (GFSS-MATCH-STRUCT, TODO.md
    // wave W5) now settle via compound_match.cpp's own attribute_and_
    // structural_selectors_hold() (PASS 2 step 5), and :placeholder-
    // shown no longer reaches this matcher at all - GFSS-SEL-REJECT-
    // ORPHAN (TODO.md, GODS_LAWS.md GL-20/GL-40, ESCOPO.md's own
    // "Recusar na leitura da folha") makes selector_parse.cpp reject it
    // at PARSE time, with its own dedicated red/green witness in
    // gfss_selector_parse_test.cpp - never silently deferred forever
    // the way this loop used to exercise. Still enumerated from
    // selector_pseudo_vocabulary.hpp's own closed list, never a
    // hand-picked subset - is_orphan_simple_pseudo() is the SAME
    // skip-by-closed-list technique the two checks below already use,
    // not a hand-picked exception.
    std::size_t deferred_simple_count = 0;
    for (const std::string_view &name : glintfx::style::detail::k_simple_pseudo_names) {
        if (glintfx::gfui::detail::state_bit_for_pseudo_class(name).has_value()) {
            continue;
        }
        if (glintfx::gfui::detail::structural_simple_kind_for_pseudo_class(name).has_value()) {
            continue;
        }
        if (glintfx::style::detail::is_orphan_simple_pseudo(name)) {
            continue;
        }
        ++deferred_simple_count;
        const std::string text = "a:" + std::string(name);
        const glintfx::style::detail::gfss_compound_selector compound = parse_one_compound(text);
        GLINTFX_CHECK(match_compound(compound, node_a) == match_verdict::deferred);
    }
    GLINTFX_CHECK_EQ(deferred_simple_count, glintfx::style::detail::k_simple_pseudo_count -
                                                glintfx::gfui::gltfx_node_state_count -
                                                std::size_t{7} - std::size_t{1});
    std::printf("gfui_compound_match_test: %zu non-state, non-structural, non-orphan simple "
                "pseudo-classes still deferred\n",
                deferred_simple_count);
    std::printf("SCANCOUNT gfui_compound_match_test.deferred_simple_pseudo_class_count=%zu\n",
                deferred_simple_count);

    // Deferral: only "not" among the five functional pseudo-classes -
    // the four An+B ones (nth-child, nth-last-child, nth-of-type,
    // nth-last-of-type) are owned by GFSS-MATCH-STRUCT now (TODO.md,
    // wave W5), argument content included, and are gfui_match_struct_
    // test.cpp's own job to prove correct - not duplicated here.
    std::size_t deferred_functional_count = 0;
    for (const std::string_view &name : glintfx::style::detail::k_functional_pseudo_names) {
        if (glintfx::gfui::detail::structural_functional_kind_for_name(name).has_value()) {
            continue;
        }
        ++deferred_functional_count;
        // Only "not" survives the skip above, and its own argument is
        // a full selector LIST (GFSS-SEL-PARSE-NOT, 05/09/2026),
        // unlike the four An+B ones this loop no longer visits - "(1)"
        // is not valid selector syntax for it, so this uses a real
        // simple selector as the argument instead.
        const std::string text = "a:" + std::string(name) + "(.zzz)";
        const glintfx::style::detail::gfss_compound_selector compound = parse_one_compound(text);
        GLINTFX_CHECK(match_compound(compound, node_a) == match_verdict::deferred);
    }
    GLINTFX_CHECK_EQ(deferred_functional_count,
                     glintfx::style::detail::k_functional_pseudo_count - std::size_t{4});
    std::printf("gfui_compound_match_test: %zu functional pseudo-class (\"not\") still deferred\n",
                deferred_functional_count);
    std::printf("SCANCOUNT gfui_compound_match_test.deferred_functional_pseudo_class_count=%zu\n",
                deferred_functional_count);

    // Deferral: every pseudo-element (GFSS-SEL-PSEUDO-ELEMENT, 05/09/
    // 2026), enumerated whole from selector_pseudo_vocabulary.hpp's own
    // closed list (GODS_LAWS.md L-17/GL-40), never a hand-picked
    // sample. A pseudo-element ("::before", "::after") asks for a box
    // that does not exist in the consumer's tree - a node-only pass
    // like this one cannot judge it, so it defers the same way a
    // pseudo_function does (compound_match.cpp's own note_pseudo_
    // class_selector() comment, and LAYOUT-PSEUDO-BOXES's own future
    // scope, never this fatia's).
    std::size_t deferred_pseudo_element_count = 0;
    for (const std::string_view &name : glintfx::style::detail::k_pseudo_element_names) {
        ++deferred_pseudo_element_count;
        const std::string text = "a::" + std::string(name);
        const glintfx::style::detail::gfss_compound_selector compound = parse_one_compound(text);
        GLINTFX_CHECK(match_compound(compound, node_a) == match_verdict::deferred);
    }
    GLINTFX_CHECK_EQ(deferred_pseudo_element_count, glintfx::style::detail::k_pseudo_element_count);
    std::printf("gfui_compound_match_test: %zu pseudo-elements deferred\n",
                deferred_pseudo_element_count);
    std::printf("SCANCOUNT gfui_compound_match_test.deferred_pseudo_element_count=%zu\n",
                deferred_pseudo_element_count);

    // Rejection beats deferral: an id that never matches settles the
    // answer before :first-child (this fatia's own, deferred) is even
    // considered.
    GLINTFX_CHECK(match_compound(parse_one_compound("#nope:first-child"), node_a) ==
                  match_verdict::rejected);
}

// --- fatia D: classes - repetition, early stop, 64-requirement fallback ---

namespace {

// Wraps fake_arena's own for_each_class() to count how many times the
// VISITOR (whoever it is) was invoked before it stopped - not how many
// times for_each_class() itself was called (fake_counting_tree.hpp
// already proves that count, fatia E below). This is the ONLY way to
// observe visit_class_for_requirements()'s own early stop from outside
// compound_match.cpp: the fixture's own for_each_class relays every
// call to the real visitor while counting it first.
struct class_visit_relay {
    glintfx::gfui::gltfx_node_class_visitor_fn original_visit = nullptr;
    void *original_context = nullptr;
    std::size_t *visit_count = nullptr;
};

// NOLINTNEXTLINE(misc-const-correctness) reason: the visit callback fixes this type
[[nodiscard]] bool count_then_forward_visit(void *raw_relay, std::string_view class_name) noexcept {
    const auto *relay = static_cast<const class_visit_relay *>(raw_relay);
    ++(*relay->visit_count);
    return relay->original_visit(relay->original_context, class_name);
}

struct class_visit_counting_tree {
    const glintfx::test::fake_arena::arena *arena = nullptr;
    std::size_t *visit_count = nullptr;
};

void for_each_class_counting_visits(const void *tree_ptr, const void *node,
                                    glintfx::gfui::gltfx_node_class_visitor_fn visit,
                                    void *visitor_context) noexcept {
    const auto *counting_tree = static_cast<const class_visit_counting_tree *>(tree_ptr);
    class_visit_relay relay{.original_visit = visit,
                            .original_context = visitor_context,
                            .visit_count = counting_tree->visit_count};
    glintfx::test::fake_arena::for_each_class(counting_tree->arena, node, &count_then_forward_visit,
                                              &relay);
}

[[nodiscard]] const glintfx::gfui::gltfx_node_facts &visit_counting_facts() noexcept {
    static const glintfx::gfui::gltfx_node_facts k_facts = [] {
        glintfx::gfui::gltfx_node_facts f = glintfx::test::fake_arena::facts();
        f.for_each_class = &for_each_class_counting_visits;
        return f;
    }();
    return k_facts;
}

[[nodiscard]] glintfx::gfui::gltfx_node_view
make_visit_counting_view(const class_visit_counting_tree &counting_tree,
                         std::size_t index) noexcept {
    return glintfx::gfui::gltfx_node_view{
        .facts = &visit_counting_facts(),
        .tree = &counting_tree,
        .node = glintfx::test::fake_arena::detail::encode_index(index),
    };
}

} // namespace

GLINTFX_TEST(match_compound_classes_bitmask_repetition_stop_and_fallback) {
    using glintfx::gfui::detail::match_compound;
    using glintfx::gfui::detail::match_verdict;
    using glintfx::test::fake_arena::arena;
    using glintfx::test::fake_arena::entry;
    using glintfx::test::fake_arena::k_no_index;
    using glintfx::test::fake_arena::view;

    arena tree;
    const std::size_t index = tree.add(entry{
        .tag = "a",
        .id = "",
        .classes = {"alpha", "beta", "gamma"},
        .attributes = {},
        .state = glintfx::gfui::gltfx_node_state::none,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    const glintfx::gfui::gltfx_node_view node = view(tree, index);

    GLINTFX_CHECK(match_compound(parse_one_compound(".alpha.gamma"), node) ==
                  match_verdict::matched);
    GLINTFX_CHECK(match_compound(parse_one_compound(".alpha.zzz"), node) ==
                  match_verdict::rejected);
    GLINTFX_CHECK(match_compound(parse_one_compound(".Alpha"), node) == match_verdict::rejected);

    // Repeated class in the consumer's OWN enumeration must not be
    // double-counted by a counter - the mutation a bit-per-requirement
    // scheme exists to defeat (compound_match.cpp's own comment).
    const std::size_t repeated_index = tree.add(entry{
        .tag = "a",
        .id = "",
        .classes = {"beta", "beta"},
        .attributes = {},
        .state = glintfx::gfui::gltfx_node_state::none,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    const glintfx::gfui::gltfx_node_view repeated_node = view(tree, repeated_index);
    GLINTFX_CHECK(match_compound(parse_one_compound(".beta.gamma"), repeated_node) ==
                  match_verdict::rejected);

    // Early stop: [alpha, beta, gamma] visited in author order; the
    // enumeration stops the MOMENT every requirement is satisfied.
    struct stop_case {
        std::string_view selector_text;
        std::size_t expected_visits = 0;
    };
    const std::array<stop_case, 3> stop_cases{{
        {".alpha", 1},
        {".gamma.alpha", 3},
        {".beta", 2},
    }};
    for (const stop_case &c : stop_cases) {
        std::size_t visit_count = 0;
        const class_visit_counting_tree counting_tree{.arena = &tree, .visit_count = &visit_count};
        const glintfx::gfui::gltfx_node_view counting_view =
            make_visit_counting_view(counting_tree, index);
        const glintfx::style::detail::gfss_compound_selector compound =
            parse_one_compound(c.selector_text);
        // Verdict discarded on purpose - this loop measures visit
        // COUNT (compound_match.hpp's own match_compound() is
        // [[nodiscard]]), so the read itself keeps GODS_LAWS.md GL-40's
        // own "never a green without looking" contract honored.
        const match_verdict verdict = match_compound(compound, counting_view);
        (void)verdict;
        GLINTFX_CHECK_EQ(visit_count, c.expected_visits);
    }
    std::printf("gfui_compound_match_test: %zu early-stop visit-count cases checked\n",
                stop_cases.size());
    std::printf("SCANCOUNT gfui_compound_match_test.early_stop_visit_count_cases=%zu\n",
                stop_cases.size());

    // Fallback: a compound with MORE than 64 class requirements
    // (k_class_requirement_bitmask_capacity) - correct either way, one
    // step past the boundary (GODS_LAWS.md L-43: test a step past a
    // widened limit, not only the exact edge).
    std::vector<std::string> big_classes;
    big_classes.reserve(65);
    for (std::size_t i = 0; i < 65; ++i) {
        big_classes.push_back("c" + std::to_string(i));
    }
    const std::size_t big_index = tree.add(entry{
        .tag = "a",
        .id = "",
        .classes = big_classes,
        .attributes = {},
        .state = glintfx::gfui::gltfx_node_state::none,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    const glintfx::gfui::gltfx_node_view big_node = view(tree, big_index);

    std::string all_present_text = "a";
    for (std::size_t i = 0; i < 65; ++i) {
        all_present_text += ".c" + std::to_string(i);
    }
    const glintfx::style::detail::gfss_compound_selector all_present_compound =
        parse_one_compound(all_present_text);
    GLINTFX_CHECK(match_compound(all_present_compound, big_node) == match_verdict::matched);

    std::string one_missing_text = "a";
    for (std::size_t i = 0; i < 64; ++i) {
        one_missing_text += ".c" + std::to_string(i);
    }
    one_missing_text += ".zzz_missing";
    const glintfx::style::detail::gfss_compound_selector one_missing_compound =
        parse_one_compound(one_missing_text);
    GLINTFX_CHECK(match_compound(one_missing_compound, big_node) == match_verdict::rejected);
    std::printf("gfui_compound_match_test: 65-class fallback checked (all-present matched, "
                "65th-absent rejected)\n");
}

// --- fatia E: D-MS-7's own call order, proved by counting real calls ---

GLINTFX_TEST(match_compound_call_order_and_short_circuit_over_counting_tree) {
    using glintfx::gfui::detail::match_compound;
    using glintfx::gfui::detail::match_verdict;
    using glintfx::test::fake_arena::arena;
    using glintfx::test::fake_arena::entry;
    using glintfx::test::fake_arena::k_no_index;

    arena tree;
    const std::size_t index = tree.add(entry{
        .tag = "a",
        .id = "one",
        .classes = {"alpha"},
        .attributes = {},
        .state = glintfx::gfui::gltfx_node_state::hover,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });

    struct order_case {
        std::string_view selector_text;
        match_verdict expected_verdict = match_verdict::rejected;
        glintfx::test::fake_counting::counters expected_counts{};
    };
    const std::array<order_case, 6> cases{{
        {"div#nope.alpha:hover",
         match_verdict::rejected,
         {.tag_name = 0,
          .id = 1,
          .for_each_class = 0,
          .attribute = 0,
          .state = 0,
          .parent = 0,
          .previous_sibling = 0,
          .next_sibling = 0,
          .child_count = 0,
          .first_child = 0}},
        {"a#one:active",
         match_verdict::rejected,
         {.tag_name = 0,
          .id = 1,
          .for_each_class = 0,
          .attribute = 0,
          .state = 1,
          .parent = 0,
          .previous_sibling = 0,
          .next_sibling = 0,
          .child_count = 0,
          .first_child = 0}},
        {"b#one:hover",
         match_verdict::rejected,
         {.tag_name = 1,
          .id = 1,
          .for_each_class = 0,
          .attribute = 0,
          .state = 1,
          .parent = 0,
          .previous_sibling = 0,
          .next_sibling = 0,
          .child_count = 0,
          .first_child = 0}},
        {"a#one.zzz",
         match_verdict::rejected,
         {.tag_name = 1,
          .id = 1,
          .for_each_class = 1,
          .attribute = 0,
          .state = 0,
          .parent = 0,
          .previous_sibling = 0,
          .next_sibling = 0,
          .child_count = 0,
          .first_child = 0}},
        {"#a#b",
         match_verdict::rejected,
         {.tag_name = 0,
          .id = 0,
          .for_each_class = 0,
          .attribute = 0,
          .state = 0,
          .parent = 0,
          .previous_sibling = 0,
          .next_sibling = 0,
          .child_count = 0,
          .first_child = 0}},
        // ":scope", not ":first-child" - the latter is owned by
        // GFSS-MATCH-STRUCT now (compound_match.hpp's own updated
        // header comment) and would cost an extra previous_sibling()
        // call to settle, muddying what this case exists to prove: the
        // deferred half of a compound costs NOTHING when the owned
        // half already holds. Was ":placeholder-shown" until GFSS-SEL-
        // REJECT-ORPHAN (TODO.md, GODS_LAWS.md GL-20/GL-40) made
        // selector_parse.cpp reject that name at parse time - ":scope"
        // is still unowned by THIS matcher today (GFSS-MATCH-COMBINE's
        // own future job, docs/node-view-and-matching.md), so it still
        // proves the exact same zero-cost deferral this case exists
        // for.
        {"a#one.alpha:scope",
         match_verdict::deferred,
         {.tag_name = 1,
          .id = 1,
          .for_each_class = 1,
          .attribute = 0,
          .state = 0,
          .parent = 0,
          .previous_sibling = 0,
          .next_sibling = 0,
          .child_count = 0,
          .first_child = 0}},
    }};

    for (const order_case &c : cases) {
        glintfx::test::fake_counting::counters counts{};
        const glintfx::test::fake_counting::tree counting_tree{.arena = &tree, .counts = &counts};
        const glintfx::gfui::gltfx_node_view node =
            glintfx::test::fake_counting::view(counting_tree, index);
        const glintfx::style::detail::gfss_compound_selector compound =
            parse_one_compound(c.selector_text);
        const match_verdict verdict = match_compound(compound, node);
        GLINTFX_CHECK(verdict == c.expected_verdict);
        GLINTFX_CHECK_EQ(counts.tag_name, c.expected_counts.tag_name);
        GLINTFX_CHECK_EQ(counts.id, c.expected_counts.id);
        GLINTFX_CHECK_EQ(counts.for_each_class, c.expected_counts.for_each_class);
        GLINTFX_CHECK_EQ(counts.attribute, c.expected_counts.attribute);
        GLINTFX_CHECK_EQ(counts.state, c.expected_counts.state);
        GLINTFX_CHECK_EQ(counts.parent, c.expected_counts.parent);
        GLINTFX_CHECK_EQ(counts.previous_sibling, c.expected_counts.previous_sibling);
        GLINTFX_CHECK_EQ(counts.next_sibling, c.expected_counts.next_sibling);
        GLINTFX_CHECK_EQ(counts.child_count, c.expected_counts.child_count);
        GLINTFX_CHECK_EQ(counts.first_child, c.expected_counts.first_child);
    }
    std::printf("gfui_compound_match_test: %zu call-order/short-circuit cases checked over the "
                "counting fixture\n",
                cases.size());
    std::printf("SCANCOUNT gfui_compound_match_test.call_order_short_circuit_cases=%zu\n",
                cases.size());
}

// GFSS-IDENT-ESCAPE-DECODE (D-WP1-0122), end to end: real selector text
// through the real parser into the real matcher. The node is built by
// the eight-fact contract; the selector is parsed, never hand-built.
GLINTFX_TEST(match_compound_decodes_escaped_class_and_id_before_comparing) {
    using glintfx::gfui::detail::match_compound;
    using glintfx::gfui::detail::match_verdict;
    using glintfx::style::detail::parse_selector_list;
    using glintfx::test::fake_arena::arena;
    using glintfx::test::fake_arena::entry;
    using glintfx::test::fake_arena::k_no_index;
    using glintfx::test::fake_arena::view;

    arena tree;
    const std::size_t decoded = tree.add(entry{
        .tag = "p",
        .id = "123",
        .classes = {"a:b", "x\\41"},
        .attributes = {},
        .state = glintfx::gfui::gltfx_node_state::none,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    const std::size_t decoy = tree.add(entry{
        .tag = "p",
        .id = "",
        .classes = {"a\\:b", "xA"},
        .attributes = {},
        .state = glintfx::gfui::gltfx_node_state::none,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    const auto node_decoded = view(tree, decoded);
    const auto node_decoy = view(tree, decoy);

    const auto dot = parse_selector_list(".a\\:b");
    GLINTFX_CHECK(dot.ok);
    if (dot.ok) {
        const auto &compound = dot.value.selectors.front().head;
        GLINTFX_CHECK(match_compound(compound, node_decoded) == match_verdict::matched);
        GLINTFX_CHECK(match_compound(compound, node_decoy) == match_verdict::rejected);
    }
    const auto id = parse_selector_list("#\\31 23");
    GLINTFX_CHECK(id.ok);
    if (id.ok) {
        GLINTFX_CHECK(match_compound(id.value.selectors.front().head, node_decoded) ==
                      match_verdict::matched);
    }
    // Decoded ONCE: `.x\5c 41` names the class x\41, so the node holding
    // "xA" must not match. A second decode would turn x\41 into xA.
    const auto once = parse_selector_list(".x\\5c 41");
    GLINTFX_CHECK(once.ok);
    if (once.ok) {
        const auto &compound = once.value.selectors.front().head;
        GLINTFX_CHECK(match_compound(compound, node_decoded) == match_verdict::matched);
        GLINTFX_CHECK(match_compound(compound, node_decoy) == match_verdict::rejected);
    }
}

// Ownership (D-WP1-0122, the risk this fatia introduces): a selector
// whose name is now an owned std::string must still match after the
// result is MOVED into a vector that grows and reallocates. Run under
// ASan (--sanitizer-only); a view left pointing into the old buffer
// would be a use-after-free there.
GLINTFX_TEST(parsed_selector_moved_then_matched_is_still_correct_under_asan) {
    using glintfx::gfui::detail::match_compound;
    using glintfx::gfui::detail::match_verdict;
    using glintfx::style::detail::gfss_complex_selector;
    using glintfx::style::detail::parse_selector_list;
    using glintfx::test::fake_arena::arena;
    using glintfx::test::fake_arena::entry;
    using glintfx::test::fake_arena::k_no_index;
    using glintfx::test::fake_arena::view;

    auto parsed = parse_selector_list(".a\\:b#x");
    GLINTFX_CHECK(parsed.ok);
    if (!parsed.ok) {
        return;
    }
    std::vector<gfss_complex_selector> moved;
    moved.push_back(std::move(parsed.value.selectors.front()));
    for (std::size_t i = 0; i < 256; ++i) {
        moved.push_back(gfss_complex_selector{});
    }
    arena tree;
    const std::size_t node_index = tree.add(entry{
        .tag = "p",
        .id = "x",
        .classes = {"a:b"},
        .attributes = {},
        .state = glintfx::gfui::gltfx_node_state::none,
        .parent = k_no_index,
        .previous_sibling = k_no_index,
        .next_sibling = k_no_index,
        .child_count = 0,
        .first_child = k_no_index,
    });
    GLINTFX_CHECK(match_compound(moved.front().head, view(tree, node_index)) ==
                  match_verdict::matched);
}
