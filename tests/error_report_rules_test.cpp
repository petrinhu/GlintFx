// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/error_report_rules_test.cpp - APP-MAIN 2 error report, the pure rules (os-app-main-2.md,
// criteria 9a, 9b and 17; plan "caixa de erro A", DC-5 and DC-6). The console and stderr facts are
// plain values here, so the table is proved on every system (GODS_LAWS.md GL-04). No handle, no
// window, no console is touched.

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "platform/error_report_rules.hpp"

namespace {

using glintfx::platform::console_from_process_count;
using glintfx::platform::console_state;
using glintfx::platform::handle_kind;
using glintfx::platform::stderr_from_handle;
using glintfx::platform::stderr_target;

} // namespace

// DC-5: one process on the console is `alone`; two or more are `shared`.
GLINTFX_TEST(console_with_one_process_is_alone) {
    GLINTFX_CHECK(console_from_process_count(1U, true) == console_state::alone);
    GLINTFX_CHECK(console_from_process_count(1U, false) == console_state::alone);
}

GLINTFX_TEST(console_with_two_or_more_processes_is_shared) {
    GLINTFX_CHECK(console_from_process_count(2U, true) == console_state::shared);
    GLINTFX_CHECK(console_from_process_count(7U, true) == console_state::shared);
}

// DC-5: no process counted and no code page: the process has no console at all.
GLINTFX_TEST(no_process_and_no_code_page_is_none) {
    GLINTFX_CHECK(console_from_process_count(0U, false) == console_state::none);
}

// DC-5: no process counted but a code page is set: the query failed, so the answer is the
// conservative `shared`, never a guess of `alone` or `none`.
GLINTFX_TEST(no_process_with_code_page_is_shared_conservatively) {
    GLINTFX_CHECK(console_from_process_count(0U, true) == console_state::shared);
}

// DC-6: a handle that is null or invalid is `none`, whatever the file type says.
GLINTFX_TEST(invalid_stderr_handle_is_none) {
    for (const auto kind :
         {handle_kind::character, handle_kind::disk, handle_kind::pipe, handle_kind::unknown}) {
        GLINTFX_CHECK(stderr_from_handle(false, kind, true) == stderr_target::none);
        GLINTFX_CHECK(stderr_from_handle(false, kind, false) == stderr_target::none);
    }
}

// DC-6: a character device whose console mode can be read is a terminal.
GLINTFX_TEST(character_device_with_console_mode_is_console) {
    GLINTFX_CHECK(stderr_from_handle(true, handle_kind::character, true) == stderr_target::console);
}

// DC-6, the NUL rule: NUL is also a character device, but its console mode query fails. It is
// `redirected`, so the process whose stderr goes to NUL never asks for a box.
GLINTFX_TEST(nul_device_counts_as_redirected_not_console) {
    GLINTFX_CHECK(stderr_from_handle(true, handle_kind::character, false) ==
                  stderr_target::redirected);
}

// DC-6: a file, a pipe and an unknown type are `redirected`: the caller reads them there.
GLINTFX_TEST(file_pipe_and_unknown_are_redirected) {
    GLINTFX_CHECK(stderr_from_handle(true, handle_kind::disk, true) == stderr_target::redirected);
    GLINTFX_CHECK(stderr_from_handle(true, handle_kind::pipe, true) == stderr_target::redirected);
    GLINTFX_CHECK(stderr_from_handle(true, handle_kind::unknown, true) ==
                  stderr_target::redirected);
}
