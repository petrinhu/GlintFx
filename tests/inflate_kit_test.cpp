// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <print>
#include <span>
#include <string_view>
#include <vector>

#include "compression/inflate_begin.hpp"
#include "compression/inflate_machine.hpp"
#include "compression/inflate_state.hpp"

#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/inflate_declared_divergences.hpp"
#include "harness/test_registry.hpp"

// inflate_kit_test.cpp - IMG-INFLATE, commit 3, criterion (a) (TODO.md; GODS_LAWS.md GL-20, GL-40).
// Every fixture of the committed kit: the oracle accepts it and the inflate accepts it with the
// same bytes, or the oracle refuses it and the inflate refuses it for the rule named in the table
// below (written from the manifest's refusal column, D-W8-1876). The count of the fixtures comes
// from the array, never a literal.

namespace glintfx::test_support {
#include "fixtures/inflate/inflate_fixtures.inc"
} // namespace glintfx::test_support

namespace {

using glintfx::compression::detail::inflate_begin;
using glintfx::compression::detail::inflate_refusal;
using glintfx::compression::detail::inflate_result;
using glintfx::compression::detail::inflate_run;
using glintfx::compression::detail::inflate_state;
using glintfx::compression::detail::inflate_status;
using glintfx::test_support::declared_divergence;
using glintfx::test_support::declared_for;
using glintfx::test_support::inflate_hostile_fixture;
using glintfx::test_support::k_declared_divergences;

// The input of the kit: a byte span whose unread part is peek(); advance() moves it.
struct span_source {
    std::span<const std::byte> data;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept { return data.subspan(taken); }
    void advance(std::size_t count) noexcept { taken += count; }
};

struct expected_refusal {
    std::string_view name;
    inflate_refusal refusal{};
};

// The refusal each hostile fixture of the kit must give: the rule of the manifest's comment, by
// name.
constexpr std::array<expected_refusal, 19> k_expected_refusals = {{
    {"hostil-btype-11", inflate_refusal::block_type_reserved},
    {"hostil-len-nlen-divergem", inflate_refusal::stored_length_mismatch},
    {"hostil-hlit-acima-de-286", inflate_refusal::literal_length_count},
    {"hostil-hdist-acima-de-30", inflate_refusal::distance_count},
    {"hostil-repeticao-16-sem-anterior", inflate_refusal::repeat_without_previous},
    {"hostil-repeticao-passa-de-hlit-hdist", inflate_refusal::repeat_past_end},
    {"hostil-tabela-de-codigo-sobre-inscrita", inflate_refusal::code_oversubscribed},
    {"hostil-tabela-incompleta", inflate_refusal::code_incomplete},
    {"hostil-eob-sem-codigo", inflate_refusal::end_of_block_missing},
    {"hostil-simbolo-286", inflate_refusal::length_symbol_undefined},
    {"hostil-simbolo-287", inflate_refusal::length_symbol_undefined},
    {"hostil-distancia-30", inflate_refusal::distance_symbol_undefined},
    {"hostil-distancia-31", inflate_refusal::distance_symbol_undefined},
    {"hostil-distancia-antes-do-inicio", inflate_refusal::distance_too_far_back},
    {"hostil-zlib-cm-diferente-de-8", inflate_refusal::zlib_compression_method},
    {"hostil-zlib-cinfo-acima-de-7", inflate_refusal::zlib_window_size},
    {"hostil-zlib-fcheck-errado", inflate_refusal::zlib_header_check},
    {"hostil-zlib-fdict-ligado", inflate_refusal::zlib_preset_dictionary},
    {"hostil-zlib-adler32-errado", inflate_refusal::adler32_mismatch},
}};

inflate_refusal expected_for(std::string_view name) {
    for (const expected_refusal &entry : k_expected_refusals) {
        if (entry.name == name) {
            return entry.refusal;
        }
    }
    return inflate_refusal::none;
}

} // namespace

GLINTFX_TEST(kit_every_fixture_matches_the_oracle_verdict_and_bytes) {
    std::size_t analysed = 0;
    std::size_t accepted = 0;
    std::size_t refused = 0;
    for (const inflate_hostile_fixture &fixture : glintfx::test_support::k_inflate_fixtures) {
        const auto state = std::make_unique<inflate_state>();
        inflate_begin(*state, fixture.zlib_wrapped, true);
        const auto input = std::as_bytes(fixture.stream);
        span_source source{input};
        std::vector<std::byte> out(65536);
        const inflate_result result = inflate_run(*state, source, out);
        const declared_divergence *declared = declared_for(fixture.name);
        if (declared != nullptr) {
            // The oracle accepts it, we refuse it, and the refusal is the declared one.
            GLINTFX_CHECK(fixture.accepted);
            GLINTFX_CHECK(result.status == inflate_status::refused);
            GLINTFX_CHECK(state->refusal == declared->ours);
            ++refused;
        } else if (fixture.accepted) {
            GLINTFX_CHECK(result.status == inflate_status::done);
            GLINTFX_CHECK_EQ(result.written, fixture.expected.size());
            for (std::size_t index = 0; index < result.written; ++index) {
                GLINTFX_CHECK_EQ(std::to_integer<std::uint8_t>(out[index]),
                                 fixture.expected[index]);
            }
            ++accepted;
        } else {
            GLINTFX_CHECK(result.status == inflate_status::refused);
            GLINTFX_CHECK(state->refusal == expected_for(fixture.name));
            ++refused;
        }
        ++analysed;
    }
    const std::size_t found = std::size(glintfx::test_support::k_inflate_fixtures);
    // Every declared entry names exactly one fixture: an entry without a fixture, or a name twice
    // in the kit, fails here and is never skipped.
    std::size_t matched_entries = 0;
    for (const declared_divergence &entry : k_declared_divergences) {
        std::size_t hits = 0;
        for (const inflate_hostile_fixture &fixture : glintfx::test_support::k_inflate_fixtures) {
            if (fixture.name == entry.name) {
                ++hits;
            }
        }
        if (hits == 1) {
            ++matched_entries;
        }
        GLINTFX_CHECK_EQ(hits, std::size_t{1});
        std::println("divergencia_declarada={} oraculo=ok nosso={}", entry.name, entry.ours_name);
    }
    const std::size_t declared_count = std::size(k_declared_divergences);
    std::println("encontrados={} analisados={} falharam=0 aceitos={} recusados={} "
                 "divergencias_declaradas={}",
                 found, analysed, accepted, refused, matched_entries);
    GLINTFX_CHECK(found != 0);
    GLINTFX_CHECK_EQ(analysed, found);
    GLINTFX_CHECK(declared_count != 0);
    GLINTFX_CHECK_EQ(matched_entries, declared_count);
}
