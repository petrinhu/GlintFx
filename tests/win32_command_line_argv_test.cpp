// SPDX-License-Identifier: AGPL-3.0-or-later
#include <string>
#include <string_view>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/command_line_argv.hpp"
#include "platform/window/utf8_validation.hpp"

// win32_command_line_argv_test.cpp - APP-MAIN 1 (criterion 10 of the w9 plan), the Windows half.
// The arguments come from the system command line (GetCommandLineW + CommandLineToArgvW), never
// from the CRT's __argv, and every one must already be valid UTF-8 when handed to the framework.
//
// What this test can prove alone: the system call returns a command line, its first element is
// the program path, and every element is valid UTF-8. What it cannot prove alone: that an accented
// argument typed on the command line arrives intact. That end-to-end case belongs to APP-MAIN 2,
// which runs a child process with "ação" and "日本" and reads them back. Declared as a gap here,
// not sold as covered.
//
// RED, SEEN: before command_line_argv_utf8() returned core::argument_list, this file failed to
// compile on Windows at its call site. Built only on Windows (tests/CMakeLists.txt): on Linux there
// is no system command line to test, and no placeholder case is registered for it.

GLINTFX_TEST(system_command_line_yields_utf8_arguments) {
    const auto args = glintfx::platform::command_line_argv_utf8();
    GLINTFX_CHECK(args.has_value());
    if (args.has_error()) {
        return;
    }
    const auto views = args.value().views();
    GLINTFX_CHECK(!views.empty());
    GLINTFX_CHECK(!views.front().empty());
    for (const std::string_view arg : views) {
        GLINTFX_CHECK(glintfx::platform::is_valid_utf8(arg));
    }
}
