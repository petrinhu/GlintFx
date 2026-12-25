// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "compression/inflate_state.hpp"
#include "harness/hostile_fixture.hpp"

// inflate_declared_divergences.hpp - the only place where the tests write "the inflate refuses
// what the zlib oracle accepts" (D-WP1-0068, ajuste-284.md §1). The kit itself is never edited: its
// `accepted` is the oracle's verdict, checked by hostile_kit_check.py, and stays so. Each entry
// names the fixture, the oracle verdict (ok, by the manifest) and our refusal, which must be the
// one written here and no other. An entry that finds no fixture, or a fixture that matches two
// entries, fails the kit test.

namespace glintfx::test_support {

struct declared_divergence {
    std::string_view name;
    compression::detail::inflate_refusal ours{};
    std::string_view ours_name; // the name printed by the kit test, beside the refusal
};

// D-WP1-0069 and the leader's decision of 04/12/26 (AskUserQuestion, "Recusar, pelo texto
// estrito"): symbol 284 with extra bits 31 reaches length 258, which only the symbol 285 may
// give, so it is refused as an undefined length. The oracle (zlib) accepts it.
inline constexpr std::array<declared_divergence, 1> k_declared_divergences = {{
    {"hostil-284-com-extra-31", compression::detail::inflate_refusal::length_symbol_undefined,
     "length_symbol_undefined"},
}};

// The declared entry for this fixture name, or nullptr when the fixture is not declared.
[[nodiscard]] inline const declared_divergence *declared_for(std::string_view name) noexcept {
    for (const declared_divergence &entry : k_declared_divergences) {
        if (entry.name == name) {
            return &entry;
        }
    }
    return nullptr;
}

// "Our inflate accepts this fixture": the oracle accepts it and it is not declared. This is the
// one source of that predicate; the loops that expect bytes use it, and never fixture.accepted
// alone.
[[nodiscard]] inline bool ours_accepts(const inflate_hostile_fixture &fixture) noexcept {
    return fixture.accepted && declared_for(fixture.name) == nullptr;
}

} // namespace glintfx::test_support
