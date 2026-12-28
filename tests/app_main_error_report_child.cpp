// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/app_main_error_report_child.cpp - APP-MAIN 2 error report, end-to-end children (plan
// "caixa de erro A", W-A2, W-A3 and W-A4). Two programs, one source:
//
//   entry  (every system; `window` is the same source as WIN32 on Windows): includes
//          glintfx/app/main.hpp and hands the framework a run with NO callbacks. The framework
//          refuses it at the callbacks step, before any port, so no window is ever opened
//          (GODS_LAWS.md GL-09). The expected result is exit 1 and one stderr line.
//   probe  (GLINTFX_ERR_CHILD_PROBE, every system): calls the platform error report directly.
//          Argument "facts" writes the three facts to the file named by GLINTFX_FACTS_REPORT;
//          argument "text" writes a fixed UTF-8 line through write_error_text.
//
// The driver tests/tools/check_app_main_error_report.py decides every expected value itself, and
// this file never decides it. The probe reads no window station and opens no window.
//
// MSVC Debug: each child sends a CRT assert to stderr instead of a dialog, because these programs
// have their own main, outside the harness. The harness header is not included on purpose: it
// prints a marker line, and the driver compares the stderr bytes exactly.

#if defined(_MSC_VER)
#include <crtdbg.h>
#endif

namespace {

void send_crt_asserts_to_stderr() noexcept {
#if defined(_MSC_VER) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
}

} // namespace

#if defined(GLINTFX_ERR_CHILD_PROBE)

#include <cstdlib>
#include <fstream>
#include <string_view>

#include "platform/error_report.hpp"

namespace {

constexpr const char *facts_env_name = "GLINTFX_FACTS_REPORT";

const char *console_name(glintfx::platform::console_state state) {
    using glintfx::platform::console_state;
    switch (state) {
    case console_state::none:
        return "none";
    case console_state::alone:
        return "alone";
    case console_state::shared:
        return "shared";
    }
    return "invalid";
}

const char *stderr_name(glintfx::platform::stderr_target target) {
    using glintfx::platform::stderr_target;
    switch (target) {
    case stderr_target::console:
        return "console";
    case stderr_target::redirected:
        return "redirected";
    case stderr_target::none:
        return "none";
    }
    return "invalid";
}

int write_facts(const char *path) {
    const glintfx::platform::error_report_facts facts =
        glintfx::platform::read_error_report_facts();
    // NOLINTNEXTLINE(bugprone-signed-bitwise) reason: MSVC openmode is signed
    std::ofstream report(path, std::ios::binary | std::ios::trunc);
    if (!report) {
        return 3;
    }
    report << "console:" << console_name(facts.console) << '\n';
    report << "stderr:" << stderr_name(facts.stderr_where) << '\n';
    report << "desktop_visible:" << (facts.desktop_visible ? 1 : 0) << '\n';
    report.flush();
    return report ? 0 : 3;
}

// Fixed text with accents and the euro sign, as UTF-8 bytes written out explicitly, so no
// execution character set of the compiler can change them.
constexpr std::string_view k_text_line =
    "glintfx: teste: a\xC3\xA7\xC3\xA3o \xC3\xA9 \xC3\xBC \xE2\x82\xAC\n";

} // namespace

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
int main(int argc, char *argv[]) {
    send_crt_asserts_to_stderr();
    if (argc != 2) {
        return 2;
    }
    const std::string_view mode = argv[1];
    if (mode == "facts") {
        const char *path = std::getenv(facts_env_name);
        return path == nullptr ? 3 : write_facts(path);
    }
    if (mode == "text") {
        glintfx::platform::write_error_text(k_text_line);
        return 0;
    }
    return 2;
}

#else

#include <glintfx/app/main.hpp>
#include <glintfx/app/run_main.hpp>

// The entry program: a run that asks for a window but gives no callbacks. The box is switched off,
// so the only channel is the stderr line, and the driver reads it there.
glintfx::gltfx_app_setup gltfx_app_main(glintfx::gltfx_command_line) noexcept {
    send_crt_asserts_to_stderr();
    glintfx::gltfx_app_setup setup;
    setup.run = true;
    setup.show_error_box = false;
    return setup;
}

#endif
