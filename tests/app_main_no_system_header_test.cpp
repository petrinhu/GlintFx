// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/app_main_no_system_header_test.cpp - APP-MAIN 2, criterion 11b (os-app-main-2.md, section
// 3).
//
// main.hpp must not pull a system header nor define a system macro (WINAPI, HINSTANCE). This
// program is built WITHOUT the test harness and WITHOUT GLINTFX_MAIN_HANDLED, so the entry block of
// main.hpp is what supplies main: the program defines only gltfx_app_main, with run = false, and
// must link and return 0. The header_hygiene_test does not cover the entry block, because it
// includes main.hpp with GLINTFX_MAIN_HANDLED (see that file).
//
// It proves the header's compilation and link only: the run it reaches is the trivial run == false
// path, which returns 0; nothing else is proven by it.
// The HINSTANCE below is declared by this file. If main.hpp had brought a system HINSTANCE, this
// struct would not compile.
//
// RED, SEEN: before main.hpp has an entry block, this program has no main and does not link (an
// undefined reference to main in the linker log).

#include <glintfx/app/main.hpp>

#if defined(_WINDOWS_) || defined(_INC_WINDOWS) || defined(WINAPI)
#error "glintfx/app/main.hpp pulled a system header or defined a system macro"
#endif

using HINSTANCE = int;

glintfx::gltfx_app_setup gltfx_app_main(glintfx::gltfx_command_line) noexcept {
    glintfx::gltfx_app_setup setup;
    setup.run = false;
    setup.exit_code = 0;
    return setup;
}
