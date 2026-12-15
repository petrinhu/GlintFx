// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "glintfx/app/main.hpp"

// app/app_run_main.hpp - APP-MAIN 2, steps 4 and 9a-9d (os-app-main-2.md, section 4.3): the body of
// gltfx_run_main, over ports so that a test can drive it with fakes and never open a window.
//
// PORTS (compile-time, GL-19): read_arguments(argc, argv), write_stderr(text), show_box(text) and
// run_engine(setup). The real ports are the platform layer's; the tests pass fakes.
//
// SKELETON (TDD red step, GL-20): compiles and returns 0 without touching the ports, so every
// app_run_main_test case that expects a different code or a line fails at run time.

namespace glintfx::app {

template <class Ports>
int run_main_with(Ports &ports, int argc, const char *const *argv,
                  gltfx_app_setup (*make_app)(gltfx_command_line) noexcept) noexcept {
    (void)ports;
    (void)argc;
    (void)argv;
    (void)make_app;
    return 0;
}

} // namespace glintfx::app
