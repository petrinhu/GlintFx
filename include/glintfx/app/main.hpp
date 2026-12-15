// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <glintfx/app/app.hpp>
#include <glintfx/app/command_line.hpp>
#include <glintfx/export.hpp>

// glintfx/app/main.hpp - the program's entry point (APP-MAIN 2, os-app-main-2.md, section 4.1).
//
// The program's own code is one function, gltfx_app_main, which receives the arguments the user
// typed and returns what the run needs: the callbacks, and whether to run at all. The library's
// gltfx_run_main() does the rest: it reads the arguments, calls your function, runs the program,
// reports a failure on stderr, and returns the exit code.
//
// EXIT CODES: quit(n) gives n; a window closed by the user gives 0; a run that could not start
// gives 1 (EXIT_FAILURE), and the stderr line tells that case apart from quit(1). With run = false,
// the code is exit_code and nothing else happens.
//
// ARGUMENTS: on Windows they come from the system's command line, and argc and argv are ignored;
// on Linux they come from argv, and argv == nullptr gives an empty list. The views stay valid
// until gltfx_run_main returns (see command_line.hpp for the encoding).
//
// STATUS: this header is the first slice of the entry point. The entry itself (the main or WinMain
// this file will define unless GLINTFX_MAIN_HANDLED is set) is not in it yet.

namespace glintfx {

// What gltfx_app_main returns. show_error_box: ask the operating system for an error box when the
// run cannot start and there is no console to read the message in. run: false means "do not run",
// and the function returns exit_code at once.
struct gltfx_app_setup {
    gltfx_app_desc desc{};
    gltfx_app_callbacks callbacks{};
    bool show_error_box = true;
    bool run = true;
    int exit_code = 0;
};

// Runs the program. Returns the exit code: quit(n), 0 when the user closed the window, or 1 when
// the run could not start. make_app == nullptr is refused with exit code 1.
[[nodiscard]] GLINTFX_API int
gltfx_run_main(int argc, char **argv,
               gltfx_app_setup (*make_app)(gltfx_command_line) noexcept) noexcept;

} // namespace glintfx

// The program's own function. The library calls it with the arguments; the program defines it.
glintfx::gltfx_app_setup gltfx_app_main(glintfx::gltfx_command_line args) noexcept;
