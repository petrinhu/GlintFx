// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/app/run_main.hpp>

// glintfx/app/main.hpp - the program's entry point.
//
// This file enters one file of the program only: the one that includes it. Including it defines
// main (or WinMain, and on MSVC also main, as SDL3 does) unless GLINTFX_MAIN_HANDLED is defined
// before the include. That entry calls gltfx_run_main with the program's gltfx_app_main. A program
// that defines its own entry includes run_main.hpp instead, and defines GLINTFX_MAIN_HANDLED to
// keep this entry out of its build.
//
// EXIT CODES: the entry returns what gltfx_run_main returns (see run_main.hpp): quit(n) gives n, 0
// for a window closed by the user, 1 for a run that ends with an error (the stderr line tells it
// apart from quit(1)), and exit_code with run = false.
//
// ARGUMENTS: the views of gltfx_command_line stay valid until gltfx_run_main returns (see
// command_line.hpp for the encoding). On Windows, a program built without CMake links with
// /SUBSYSTEM set explicitly, either /SUBSYSTEM:WINDOWS or /SUBSYSTEM:CONSOLE.
//
// PROVEN BY: app_main_handled_test and app_main_no_system_header_test, on Linux. The arguments
// reach the program through this entry in app_main_arguments_test: on Linux the entry and the
// own-entry variant; on Windows the console entry and the WinMain window entry are the variants the
// CI runs, not yet observed here. The window run (WinMain) itself is not proven. No CI check proves
// the MinGW or clang-cl forms. The entry is the one place where this header defines functions:
// including it in two translation units of one program fails at link time.
//
// STATUS: this header defines the entry point (main or WinMain) unless GLINTFX_MAIN_HANDLED is set.

// The program's own function. The library calls it with the arguments; the program defines it.
glintfx::gltfx_app_setup gltfx_app_main(glintfx::gltfx_command_line args) noexcept;

#if !defined(GLINTFX_MAIN_HANDLED)
#if defined(_WIN32)
// NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) reason: SDK tag
struct HINSTANCE__;
// NOLINTNEXTLINE(misc-definitions-in-headers) reason: the entry is this header's purpose
extern "C" int __stdcall WinMain(HINSTANCE__ *, HINSTANCE__ *, char *, int) {
    return glintfx::gltfx_run_main(0, nullptr, &gltfx_app_main);
}
#if defined(_MSC_VER)
// NOLINTNEXTLINE(misc-definitions-in-headers) reason: the entry is this header's purpose
int main(int, char *[]) { return glintfx::gltfx_run_main(0, nullptr, &gltfx_app_main); }
#endif
#else
// NOLINTNEXTLINE(misc-definitions-in-headers) reason: the entry is this header's purpose
int main(int argc, char *argv[]) { return glintfx::gltfx_run_main(argc, argv, &gltfx_app_main); }
#endif
#endif
