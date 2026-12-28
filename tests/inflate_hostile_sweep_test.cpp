// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <memory>
#include <print>
#include <span>
#include <vector>

#include "compression/inflate_begin.hpp"
#include "compression/inflate_machine.hpp"
#include "compression/inflate_state.hpp"

#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/hostile_sweep.hpp"
#include "harness/test_registry.hpp"

// inflate_hostile_sweep_test.cpp - IMG-INFLATE, commit 3, criteria (d) (TODO.md; GODS_LAWS.md
// GL-40). The sweep over every fixture of the kit: each variant (every prefix and every byte
// replaced by 0x00, 0x7F, 0xFF) runs through the inflate, and its work must stay within the general
// ceiling of D-WP1-0061. The sweep's ceiling takes only the length, so the target reports the
// excess over the ceiling, and the ceiling is zero: a variant fails exactly when its work exceeds
// its allowance.

namespace glintfx::test_support {
#include "fixtures/inflate/inflate_fixtures.inc"
} // namespace glintfx::test_support

namespace {

using glintfx::compression::detail::inflate_begin;
using glintfx::compression::detail::inflate_result;
using glintfx::compression::detail::inflate_run;
using glintfx::compression::detail::inflate_state;
using glintfx::compression::detail::inflate_work;
using glintfx::compression::detail::k_inflate_table_work_max;
using glintfx::test_support::run_hostile_sweep;
using glintfx::test_support::sweep_report;

// The input of the sweep: a byte span whose unread part is peek(); advance() moves it.
struct span_source {
    std::span<const std::byte> data;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept { return data.subspan(taken); }
    void advance(std::size_t count) noexcept { taken += count; }
};

// Work above the general ceiling of one variant, or 0 when the variant is within it.
std::size_t excess_over_general_ceiling(bool zlib_wrapped, std::span<const std::uint8_t> variant) {
    const auto state = std::make_unique<inflate_state>();
    inflate_begin(*state, zlib_wrapped, true);
    span_source source{std::as_bytes(variant)};
    std::vector<std::byte> out(65536);
    const inflate_result result = inflate_run(*state, source, out);
    const std::uint64_t ceiling =
        (1 + k_inflate_table_work_max) * source.taken + result.written + k_inflate_table_work_max;
    const std::uint64_t work = inflate_work(*state);
    return work > ceiling ? static_cast<std::size_t>(work - ceiling) : 0;
}

std::size_t no_allowance(std::size_t) { return 0; }

} // namespace

GLINTFX_TEST(hostile_sweep_over_every_kit_fixture_stays_within_the_general_ceiling) {
    std::size_t found = 0;
    std::size_t analysed = 0;
    std::size_t failed = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        const sweep_report report = run_hostile_sweep(
            fixture.stream,
            [zlib = fixture.zlib_wrapped](std::span<const std::uint8_t> variant) {
                return excess_over_general_ceiling(zlib, variant);
            },
            no_allowance);
        GLINTFX_CHECK(report.passes());
        found += report.found;
        analysed += report.analysed;
        failed += report.failed;
    }
    std::println("encontrados={} analisados={} falharam={}", found, analysed, failed);
    GLINTFX_CHECK(found != 0);
}

// Criterion (d), the red of the counter: a quadratic target over a 1 KiB input fails the narrow
// ceiling (length + 16) and the general one ((1 + W_t) * length + W_t), and the failing count is
// the one counted by the definition: a variant of length L fails when L * L exceeds its ceiling,
// and the 3n replacements all have length n.
GLINTFX_TEST(quadratic_target_fails_each_ceiling_with_the_exact_count) {
    constexpr std::size_t length = 1024;
    const std::vector<std::uint8_t> input(length, 0x5A);
    const auto quadratic = [](std::span<const std::uint8_t> variant) {
        return variant.size() * variant.size();
    };
    const auto narrow = [](std::size_t size) { return size + 16; };
    const auto general = [](std::size_t size) {
        return static_cast<std::size_t>((1 + k_inflate_table_work_max) * size +
                                        k_inflate_table_work_max);
    };

    const auto expected_failures = [&](const auto &ceiling) {
        std::size_t count = 0;
        for (std::size_t size = 0; size < length; ++size) {
            count += size * size > ceiling(size) ? 1U : 0U;
        }
        count += 3 * (length * length > ceiling(length) ? length : 0U);
        return count;
    };

    const sweep_report narrow_report =
        run_hostile_sweep(std::span<const std::uint8_t>(input), quadratic, narrow);
    GLINTFX_CHECK_EQ(narrow_report.failed, expected_failures(narrow));
    const sweep_report general_report =
        run_hostile_sweep(std::span<const std::uint8_t>(input), quadratic, general);
    GLINTFX_CHECK_EQ(general_report.failed, expected_failures(general));
    std::println("narrow: encontrados={} analisados={} falharam={}", narrow_report.found,
                 narrow_report.analysed, narrow_report.failed);
    std::println("general: encontrados={} analisados={} falharam={}", general_report.found,
                 general_report.analysed, general_report.failed);
    GLINTFX_CHECK(!narrow_report.passes());
    GLINTFX_CHECK(!general_report.passes());
}
