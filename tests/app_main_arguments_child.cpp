// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/app_main_arguments_child.cpp - APP-MAIN (arguments), end-to-end child. One source, built in
// variants by tests/CMakeLists.txt:
//
//   entry   (every system): includes glintfx/app/main.hpp, so the program's own main (or WinMain on
//           a window build) is the entry. Linux: main(argc, argv). Windows console: MSVC main.
//   window  (Windows only): the same source as WIN32, so the entry is WinMain from main.hpp.
//   own     (every system): compiled with GLINTFX_ARGS_CHILD_OWN_ENTRY, which defines
//           GLINTFX_MAIN_HANDLED and its own main calling gltfx_run_main(0, nullptr, ...).
//
// The child only records the arguments it received. It writes, to the file named by the environment
// variable GLINTFX_ARGS_REPORT, one line "count:<N>" and then one line "arg:<hex>" per argument,
// the hex of the argument's UTF-8 bytes (empty argument: "arg:"). The variable holds an ASCII file
// name, relative to the child's working directory (the driver sets it). The name is never accented,
// so the narrow std::getenv and std::ofstream are exact on every system, Windows included: a path
// with accents would not survive the ANSI code page. It opens no window (run = false) and starts no
// process. Exit code 0 when the report is written, 3 when it cannot be written.
//
// tests/tools/check_app_main_arguments.py runs each variant and compares the report with values it
// decides itself. This file never decides what the expected values are.

#if defined(GLINTFX_ARGS_CHILD_OWN_ENTRY)
// Keeps main.hpp from defining the entry: the own-entry variant defines its own below.
#define GLINTFX_MAIN_HANDLED
#endif

#include <cstdlib>
#include <fstream>
#include <string>
#include <string_view>

#include <glintfx/app/main.hpp>
#include <glintfx/app/run_main.hpp>

namespace {

constexpr int exit_report_failed = 3;
constexpr const char *report_env_name = "GLINTFX_ARGS_REPORT";

// Lower-case hex of the bytes, two digits each, no separator.
std::string hex_of(std::string_view text) {
    constexpr const char *digits = "0123456789abcdef";
    std::string out;
    out.reserve(text.size() * 2U);
    for (const char byte : text) {
        const auto value = static_cast<unsigned char>(byte);
        out.push_back(digits[value >> 4U]);
        out.push_back(digits[value & 0xFU]);
    }
    return out;
}

bool write_report(const char *path, glintfx::gltfx_command_line args) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise) reason: MSVC openmode is signed
    std::ofstream report(path, std::ios::binary | std::ios::trunc);
    if (!report) {
        return false;
    }
    report << "count:" << args.size() << '\n';
    for (const std::string_view arg : args) {
        report << "arg:" << hex_of(arg) << '\n';
    }
    report.flush();
    return static_cast<bool>(report);
}

} // namespace

// The program's function: records the arguments and asks the framework not to open a window.
// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
glintfx::gltfx_app_setup gltfx_app_main(glintfx::gltfx_command_line args) noexcept {
    glintfx::gltfx_app_setup setup;
    setup.run = false;
    const char *path = std::getenv(report_env_name);
    if (path == nullptr || !write_report(path, args)) {
        setup.exit_code = exit_report_failed;
        return setup;
    }
    setup.exit_code = 0;
    return setup;
}

#if defined(GLINTFX_ARGS_CHILD_OWN_ENTRY)
// The own-entry variant: the program's main hands nullptr to the framework, which must then read
// the system's arguments. argc is passed as 0 on purpose; the framework ignores it with nullptr.
int main(int, char *[]) { return glintfx::gltfx_run_main(0, nullptr, &gltfx_app_main); }
#endif
