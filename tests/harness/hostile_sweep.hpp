// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// hostile_sweep.hpp - the hostile sweep of IMG-HOSTILE-KIT (plan section 2.4; decision
// D-W8-1888, item 1). A test tool, not product code: it is included only by tests.
//
// For an input of n bytes it generates 4 * n variants, all of them, even when the
// replacement equals the original byte:
//   - the n prefixes of length 0 to n - 1 (the truncations);
//   - each byte replaced, in turn, by 0x00, 0x7F and 0xFF (3 * n).
// Each variant is handed to the target, which returns the units of work it spent. A
// variant counts as a failure when that work is above the ceiling the caller gives for
// that variant's length. A crash or an out-of-range read is not counted here: it kills
// the process, and the ASan job of the CI shows it.
//
// The report is the GL-40 floor: `found` is the number of variants generated,
// `analysed` the number the target actually ran on, `failed` the number over the
// ceiling. `passes()` refuses an empty sweep (zero variants generated proves nothing).

namespace glintfx::test_support {

inline constexpr std::uint8_t k_sweep_replacements[3] = {0x00, 0x7F, 0xFF};

struct sweep_report {
    std::size_t found = 0;
    std::size_t analysed = 0;
    std::size_t failed = 0;

    [[nodiscard]] bool passes() const { return found != 0 && analysed == found && failed == 0; }
};

namespace detail {

template <typename Target, typename Ceiling>
void sweep_variant(std::span<const std::uint8_t> variant, Target &target, Ceiling &ceiling,
                   sweep_report &report) {
    const std::size_t work = target(variant);
    ++report.analysed;
    if (work > ceiling(variant.size())) {
        ++report.failed;
    }
}

} // namespace detail

// Sweeps one input and returns its report. `target` is called as target(span) and returns
// the work it spent; `ceiling` is called as ceiling(length) and returns the allowed work.
template <typename Target, typename Ceiling>
sweep_report run_hostile_sweep(std::span<const std::uint8_t> input, Target &&target,
                               Ceiling &&ceiling) {
    sweep_report report;
    const std::size_t n = input.size();
    report.found = n + 3 * n;
    for (std::size_t length = 0; length < n; ++length) {
        detail::sweep_variant(input.first(length), target, ceiling, report);
    }
    std::vector<std::uint8_t> buffer(input.begin(), input.end());
    for (std::size_t index = 0; index < n; ++index) {
        const std::uint8_t original = buffer[index];
        for (const std::uint8_t replacement : k_sweep_replacements) {
            buffer[index] = replacement;
            detail::sweep_variant(std::span<const std::uint8_t>(buffer), target, ceiling, report);
        }
        buffer[index] = original;
    }
    return report;
}

} // namespace glintfx::test_support
