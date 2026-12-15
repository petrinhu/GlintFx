// SPDX-License-Identifier: AGPL-3.0-or-later
// tests/app_failure_line_test.cpp - APP-MAIN 2, criteria 9a and 9b (os-app-main-2.md, section 3).
// When gltfx_run_main cannot run the program, it writes ONE line to stderr that names the step
// that failed, the error code, and the path or rejected value when there is one, and it returns
// exit code 1 (EXIT_FAILURE).
//
// Pure function, no window, no system call: this test runs on the computer, outside the queue.
//
// RED, SEEN: the skeleton of report_failure() returns an empty line, so the line tests fail at run
// time (see the log kept by the implementer in the scratchpad).

#include <string>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "app/app_failure_report.hpp"
#include "glintfx/core/err.hpp"

using glintfx::gltfx_err;
using glintfx::gltfx_err_code;
using glintfx::app::failure_report;
using glintfx::app::report_failure;

// 9b: the line has the step, the code name and the rejected value, in that order, and ends with
// no second line.
GLINTFX_TEST(failure_line_names_step_code_and_rejected_value) {
    gltfx_err err{gltfx_err_code::invalid_argument};
    err.with_rejected_value("logical_size");

    const failure_report report = report_failure("window", err);

    GLINTFX_CHECK(report.line() == "glintfx: window failed: invalid_argument (logical_size)");
    GLINTFX_CHECK(report.line().find('\n') == std::string::npos);
}

// 9b: with a path instead of a rejected value, the path is the one shown.
GLINTFX_TEST(failure_line_uses_path_when_there_is_one) {
    gltfx_err err{gltfx_err_code::invalid_argument};
    err.with_path("assets/title.png");

    const failure_report report = report_failure("window", err);

    GLINTFX_CHECK(report.line() == "glintfx: window failed: invalid_argument (assets/title.png)");
}

// 9b: with neither path nor rejected value, the line has no empty parentheses.
GLINTFX_TEST(failure_line_without_detail_has_no_parentheses) {
    const gltfx_err err{gltfx_err_code::invalid_argument};

    const failure_report report = report_failure("display", err);

    GLINTFX_CHECK(report.line() == "glintfx: display failed: invalid_argument");
}

// 9b: a detail longer than the fixed buffer still gives one line that starts with the step and the
// code, and fits the buffer. The form of the cut itself is NOT fixed by os-app-main-2.md: it is a
// pending decision of the C-level, so this test does not freeze it.
GLINTFX_TEST(failure_line_long_detail_fits_the_buffer_and_keeps_the_step) {
    gltfx_err err{gltfx_err_code::invalid_argument};
    const std::string long_path(1000, 'p');
    err.with_path(long_path);

    const failure_report report = report_failure("window", err);

    const std::string_view prefix = "glintfx: window failed: invalid_argument (";
    GLINTFX_CHECK(report.line().substr(0, prefix.size()) == prefix);
    GLINTFX_CHECK(report.line().size() <= failure_report::capacity);
    GLINTFX_CHECK(report.line().find('\n') == std::string::npos);
}

// 9a: every failure to run exits with 1 (EXIT_FAILURE), whatever the code is.
GLINTFX_TEST(failure_exit_code_is_one) {
    const gltfx_err err{gltfx_err_code::invalid_argument};

    GLINTFX_CHECK(report_failure("window", err).exit_code == 1);
}

// 9a: a quit(1) and a failure give the same number; the stderr line is what tells them apart,
// so a failure always carries a non-empty line.
GLINTFX_TEST(failure_always_carries_a_line_for_stderr) {
    const gltfx_err err{gltfx_err_code::invalid_argument};

    GLINTFX_CHECK(!report_failure("window", err).line().empty());
}
