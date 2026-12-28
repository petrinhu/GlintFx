// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include <glintfx/core/err.hpp>

// app/app_failure_report.hpp - APP-MAIN 2, criteria 9a and 9b (os-app-main-2.md, sections 3
// and 4.3).
//
// When gltfx_run_main cannot run the program, it writes ONE line to stderr:
//     glintfx: <step> failed: <code name> (<path or rejected value>)
// The parentheses appear only when the error carries a path or a rejected value. The line is built
// in a fixed buffer, never on the heap: report_failure() is noexcept, and a string that allocates
// could throw inside it (GODS_LAWS.md GL-22). The detail is written by the printable escape rule
// (core/printable_escape.hpp): bytes that do not print are written out in full, and the budget is
// the room left in the buffer. A detail that does not fit ends in "...)" after the longest whole
// prefix that fits; the start is kept and the end is cut. The marker is fixed here.
//
// Exit code: every failure to run exits with 1 (EXIT_FAILURE). A quit(1) also gives 1; the stderr
// line is what tells them apart, so a failure always carries a non-empty line.

namespace glintfx::app {

struct failure_report {
    static constexpr std::size_t capacity = 512;

    std::array<char, capacity> buffer{};
    std::size_t size = 0;
    int exit_code = 0;

    [[nodiscard]] std::string_view line() const noexcept {
        return std::string_view(buffer.data(), size);
    }
};

[[nodiscard]] failure_report report_failure(std::string_view step, const gltfx_err &err) noexcept;

} // namespace glintfx::app
