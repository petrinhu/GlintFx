// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/app/app.hpp>
#include <glintfx/app/command_line.hpp>
#include <glintfx/export.hpp>

// glintfx/app/run_main.hpp - runs the program from its own function, without a main of its own.
//
// The program's own code is one function, gltfx_app_main, which receives the arguments the user
// typed and returns what the run needs: the callbacks, and whether to run at all. The library's
// gltfx_run_main() does the rest: it reads the arguments, calls your function, runs the program,
// reports a failure on stderr, and returns the exit code. The entry point (main or WinMain) that
// calls gltfx_run_main is in main.hpp; a program that defines its own entry includes this header.
//
// EXIT CODES: quit(n) gives n; a window closed by the user gives 0. A run that ends with an error
// gives 1 (EXIT_FAILURE): a step that could not open (display, window, context, renderer, loop),
// an error from fail(), an error returned by on_start, or a frame that fails (a failed present
// included). quit(1) also gives 1, and the stderr line tells the two apart: only an error run
// writes it. With run = false, the code is exit_code and nothing else happens.
//
// ARGUMENTS: a non-null argv is copied as it came, and argc is then the count of argv (argv[0] is
// the program name and is not given to the program). A null argv means "read the arguments this
// process got from the system": on Windows the system command line, converted to UTF-8; on Linux
// /proc/self/cmdline, the bytes as the shell gave them. With a null argv, argc is ignored. The read
// happens at the start of gltfx_run_main; an argv that the program rewrote before this call can
// change what /proc/self/cmdline gives. A failed read is reported as the arguments step (exit 1,
// and a stderr line that starts with "glintfx: arguments failed:"), never as an empty list.
// On Windows, an argv that the C runtime passes to main is in the ANSI code page, not UTF-8: a
// program that wants UTF-8 passes nullptr. The views stay valid until gltfx_run_main returns (see
// command_line.hpp). PROVEN BY: app_main_arguments_test, on Linux.

namespace glintfx {

// What gltfx_app_main returns. show_error_box: when the run cannot start, the error box is asked
// for only where the console and stderr are read. In this version the Windows console and stderr
// facts are not read yet, so the box is never asked for on any system; the stderr line is the
// report. run: false means "do not run", and the function returns exit_code at once.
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
gltfx_run_main(int argc, const char *const *argv,
               gltfx_app_setup (*make_app)(gltfx_command_line) noexcept) noexcept;

} // namespace glintfx
