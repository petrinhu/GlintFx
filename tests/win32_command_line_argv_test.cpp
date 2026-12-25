// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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
// What this test can prove alone: the system call returns a command line, and every typed argument
// in the list is valid UTF-8. The list never carries the program path (decision "Sem o nome",
// D-WP1-0513), so a run with no arguments gives an empty list, and that is valid too. What it
// cannot prove alone: that an accented
// argument typed on the command line arrives intact. That end-to-end case is now covered by
// app_main_arguments_test (tests/app_main_arguments_child.cpp and
// tools/check_app_main_arguments.py), which runs child programs with "ação" and "日本" and reads
// them back. This file still proves only the conversion; the Windows child runs are observed on the
// CI, not on this machine.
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
    for (const std::string_view arg : views) {
        GLINTFX_CHECK(glintfx::platform::is_valid_utf8(arg));
    }
}
