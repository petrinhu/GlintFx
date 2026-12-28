// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/gfui/node_view.hpp>

#include "gfss/selector_ast.hpp"
#include "gfui/match_verdict.hpp"

// compound_match.hpp - GFSS-MATCH-SIMPLE (TODO.md, GODS_LAWS.md
// GL-17/GL-19/GL-20/GL-22/GL-28/GL-40; /var/tmp/glintfx-plan/gfss-match-
// simple-plano.md): "decide se UM seletor composto casa com UM nó,
// usando só os fatos que o próprio nó responde, sem olhar para nenhum
// outro nó" (plan SS1, one sentence, GODS_LAWS.md GL-17).
//
// SCOPE, WITH THE DESTINATION OF EVERYTHING LEFT OUT (plan SS1's own
// table, GROWN TWICE since the plan first shipped): type/universal/
// class/id and the five STATE pseudo-classes (hover/active/focus/
// focus-visible/checked) are judged HERE, directly. GFSS-MATCH-ATTR
// (TODO.md, wave W5) filled in every attribute selector ("[foo]",
// "[foo=bar]", the six comparison operators) by delegating to gfui/
// attribute_match.hpp's own attribute_selector_holds() - judged HERE
// too, just not by this file's own code. GFSS-MATCH-STRUCT (TODO.md,
// wave W5) filled in the eleven structural pseudo-classes (first/last/
// only-child, first/last/only-of-type, :empty, and the four An+B
// functions nth-child/nth-last-child/nth-of-type/nth-last-of-type) by
// delegating to gfui/structural_match.hpp's own two evaluators - judged
// HERE as well, for the same reason.
//
// WHAT STILL DEFERS, AND WHY EACH ONE DOES (docs/node-view-and-
// matching.md's own "What is not judged yet", updated by GFSS-MATCH-
// COMBINE, TODO.md wave W6): `:not(...)` and `:scope` anchoring USED
// TO both depend on the combinator work this file's own header
// comment named as still-missing - that work now exists
// (complex_match.hpp's own match_complex(), docs/plano-w6-folha-de-
// estilo.md fatia S-2), so THIS file keeps deferring them (a single
// compound, on its own, still cannot resolve either one - judging
// `:not()` needs to run the SAME two-level match recursively on its
// own argument, and `:scope` needs to compare against a scope root
// neither `match_compound()` nor its caller here ever receives), but
// the DEFERRED answer this function returns for them is no longer a
// dead end: deferred_simple_match.hpp's own judge_deferred_simple_
// selectors() is their new owner, called by complex_match.cpp right
// after this function returns `deferred`. `:placeholder-shown` still
// has no answer anywhere in the eight-fact contract (docs/node-view-
// and-matching.md's own gap 1, unresolved by design);
// `::before`/`::after` still ask for a box that does not exist in the
// consumer's tree at all, which is layout's job (LAYOUT-PSEUDO-BOXES),
// never a node-only judgment's - both stay deferred forever through
// this function AND through judge_deferred_simple_selectors() alike.
// Combinators and specificity are never seen here at all, structural
// pseudo-classes or not: this file's own entry point takes a single
// gfss_compound_selector, never a gfss_complex_selector's own `rest` -
// complex_match.cpp is what walks `rest`, calling back into this
// function once per compound along the way.
//
// WHY src/gfui/, NOT src/gfss/ (D-MS-1 of the plan above): ESCOPO.md
// SS4 fixes the trio - gfss is the leaf FORMAT (data), gfml the
// markup (data), gfui the motor (code, exported symbol). Matching a
// selector against a node is motor work, not format work - the SAME
// reasoning node_view.hpp's own header comment already gives for why
// the node contract itself lives in gfui/, not gfss/. This file
// depends on gfss/selector_ast.hpp (motor -> format, the correct
// direction) but nothing in gfss/ ever depends back on gfui/.
//
// INTERNAL IN THIS SLICE (GODS_LAWS.md GL-19: "o header nasce interno"):
// not installed, not exported, no GLINTFX_API anywhere in this file.
// GFSS-API (TODO.md, wave W10) is the dedicated review that decides
// what, if anything, of this gets promoted to include/glintfx/.

namespace glintfx::gfui::detail {

// The answer of match_compound(): matched (every simple selector of
// the compound was judged HERE and all hold), rejected (at least one
// judged here does NOT hold - decided BEFORE any deferred requirement
// is even looked at, plan SS3.1's own "rejeicao vence adiamento"),
// deferred (none judged here failed, but the compound also carries at
// least one simple selector this evaluator does not own - :not(...),
// :scope anchoring, :placeholder-shown, or a pseudo-element - so the
// final answer belongs to a later evaluator, this file's own header
// comment names which one for each). See match_verdict.hpp's own
// header comment for why this exact three-value type is now shared
// with complex_match.hpp's own match_complex(), not private to this
// file any more (GFSS-MATCH-COMBINE, TODO.md wave W6).
//
// WHY THREE VALUES, NOT bool (plan SS3.3): with bool, a compound
// "a:first-child" would have to answer true (a lie: :first-child was
// never looked at) or false (also a lie: it might match once the
// structural half is judged) - either one is exactly the "green
// without looking" GODS_LAWS.md GL-40 forbids. deferred tells the
// truth: "what is mine is settled; what is not mine is still open".

// `compound` is one gfss_compound_selector (glued simple selectors,
// e.g. "button.primary#ok" - no combinator inside it); `node` must have
// node != nullptr and a complete gltfx_node_facts table (the SAME
// precondition node_query.hpp's own forwarders already carry - the
// caller, GFSS-API, validates it at the query's own entry via gltfx_
// node_facts_first_missing(), not here). noexcept: no allocation
// anywhere in the algorithm (plan SS3.8), the same guarantee every
// gltfx_node_facts callback already carries across the ABI boundary.
[[nodiscard]] match_verdict match_compound(const style::detail::gfss_compound_selector &compound,
                                           const gltfx_node_view &node) noexcept;

} // namespace glintfx::gfui::detail
