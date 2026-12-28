// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/app_error_box_decision_test.cpp - APP-MAIN 2, criterion 17 (os-app-main-2.md, sections 3
// and 4.3): when gltfx_run_main fails, does it ask for the error box, and if it asks, with which
// text.
//
// The decision is a pure function of four facts: the system, the state of the console, where the
// stderr goes, and show_error_box. The box itself is a FAKE here (a function that records its
// text), so this test never shows a real dialog: an automatic test that pops a box blocks the CI
// with nobody to click it (os-app-main-2.md, section 10).
//
// DECLARED GAP (os-app-main-2.md, section 7, item 1): the box on the real screen is NOT proven. The
// decision is proven; the screen needs a Windows machine with a desktop, and the project's VM has
// been down since 14/10/2026.
//
// RED, SEEN: the skeleton of wants_error_box() answers "never", so the two "yes" rows fail at run
// time.

#include <string>
#include <string_view>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "app/app_error_box.hpp"

namespace {

using glintfx::app::console_state;
using glintfx::app::host_system;
using glintfx::app::stderr_target;

// The fake box: counts the calls and keeps the text of the last one.
struct fake_box {
    int calls = 0;
    std::string text;
};

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void record_text(void *context, std::string_view text) noexcept {
    auto &box = *static_cast<fake_box *>(context);
    ++box.calls;
    box.text = std::string(text);
}

constexpr std::string_view k_line = "glintfx: window failed: invalid_argument (logical_size)";

} // namespace

// Windows, no console, stderr to a console or to nothing, box on: the box is asked for.
GLINTFX_TEST(windows_without_console_asks_for_the_box) {
    GLINTFX_CHECK(glintfx::app::wants_error_box(
        {host_system::windows, console_state::none, stderr_target::console, true}));
    GLINTFX_CHECK(glintfx::app::wants_error_box(
        {host_system::windows, console_state::none, stderr_target::none, true}));
}

// Windows, a console of this process alone, stderr with no valid handle, box on: the box is asked
// for, the same as with a visible stderr (the reading declared in the commit of step 2).
GLINTFX_TEST(windows_alone_console_with_no_stderr_asks_for_the_box) {
    GLINTFX_CHECK(glintfx::app::wants_error_box(
        {host_system::windows, console_state::alone, stderr_target::none, true}));
}

// Windows, a console of this process alone, stderr to that console, box on: the box is asked for
// (os-app-main-2.md, table of section 4.3).
GLINTFX_TEST(windows_alone_console_asks_for_the_box) {
    GLINTFX_CHECK(glintfx::app::wants_error_box(
        {host_system::windows, console_state::alone, stderr_target::console, true}));
}

// Windows, a console shared with another process (the launching shell), stderr to that console:
// the message is read there, so no box.
GLINTFX_TEST(windows_shared_console_never_asks_for_the_box) {
    GLINTFX_CHECK(!glintfx::app::wants_error_box(
        {host_system::windows, console_state::shared, stderr_target::console, true}));
}

// Windows, stderr redirected to a file or a pipe: the caller reads it there, so no box, whatever
// the console state and show_error_box are.
GLINTFX_TEST(windows_redirected_stderr_never_asks_for_the_box) {
    for (const auto console : {console_state::none, console_state::alone, console_state::shared}) {
        GLINTFX_CHECK(!glintfx::app::wants_error_box(
            {host_system::windows, console, stderr_target::redirected, true}));
        GLINTFX_CHECK(!glintfx::app::wants_error_box(
            {host_system::windows, console, stderr_target::redirected, false}));
    }
}

// Windows, show_error_box off: no box, whatever the rest says.
GLINTFX_TEST(windows_show_error_box_off_never_asks_for_the_box) {
    for (const auto console : {console_state::none, console_state::alone, console_state::shared}) {
        GLINTFX_CHECK(!glintfx::app::wants_error_box(
            {host_system::windows, console, stderr_target::console, false}));
        GLINTFX_CHECK(!glintfx::app::wants_error_box(
            {host_system::windows, console, stderr_target::none, false}));
    }
}

// Linux, every combination: the box does not exist there, so it is never asked for.
GLINTFX_TEST(linux_never_asks_for_the_box) {
    for (const auto console : {console_state::none, console_state::alone, console_state::shared}) {
        for (const auto dest :
             {stderr_target::console, stderr_target::redirected, stderr_target::none}) {
            GLINTFX_CHECK(
                !glintfx::app::wants_error_box({host_system::other, console, dest, true}));
            GLINTFX_CHECK(
                !glintfx::app::wants_error_box({host_system::other, console, dest, false}));
        }
    }
}

// When the box is asked for, it receives the stderr line byte for byte: the same text the user
// would read in the terminal (criterion 17).
GLINTFX_TEST(asked_box_receives_the_stderr_line_byte_for_byte) {
    fake_box box;
    glintfx::app::show_error_box_if_wanted(
        {host_system::windows, console_state::none, stderr_target::none, true}, k_line,
        &record_text, &box);
    GLINTFX_CHECK(box.calls == 1);
    GLINTFX_CHECK(box.text == k_line);
}

// When the box is not asked for, the fake is never called.
GLINTFX_TEST(unasked_box_is_never_called) {
    fake_box box;
    glintfx::app::show_error_box_if_wanted(
        {host_system::windows, console_state::shared, stderr_target::console, true}, k_line,
        &record_text, &box);
    glintfx::app::show_error_box_if_wanted(
        {host_system::other, console_state::none, stderr_target::none, true}, k_line, &record_text,
        &box);
    glintfx::app::show_error_box_if_wanted(
        {host_system::windows, console_state::none, stderr_target::none, false}, k_line,
        &record_text, &box);
    GLINTFX_CHECK(box.calls == 0);
}

// DC-4 (plan "caixa de erro A"): a window station that is not visible (a service, a CI session
// without a desktop) never gets the box, because a modal box there would block its caller forever.
// Every other row that asks for the box is switched off by this one fact alone.
GLINTFX_TEST(invisible_desktop_never_asks_for_the_box) {
    for (const auto console : {console_state::none, console_state::alone, console_state::shared}) {
        for (const auto dest : {stderr_target::console, stderr_target::none}) {
            GLINTFX_CHECK(
                !glintfx::app::wants_error_box({host_system::windows, console, dest, true, false}));
        }
    }
}

// DC-4: the visible desktop keeps the rows of the table as they were: a console alone still asks.
GLINTFX_TEST(visible_desktop_keeps_the_table_rows) {
    GLINTFX_CHECK(glintfx::app::wants_error_box(
        {host_system::windows, console_state::alone, stderr_target::console, true, true}));
    GLINTFX_CHECK(glintfx::app::wants_error_box(
        {host_system::windows, console_state::none, stderr_target::none, true, true}));
}
