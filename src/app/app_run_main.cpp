// SPDX-License-Identifier: AGPL-3.0-or-later

#include "app/app_run_main.hpp"

// SKELETON (TDD red step, GL-20): gltfx_run_main is declared in glintfx/app/main.hpp and exported;
// the real ports and the real body come in the following steps. Until then it answers 0.
namespace glintfx {

int gltfx_run_main(int argc, const char *const *argv,
                   gltfx_app_setup (*make_app)(gltfx_command_line) noexcept) noexcept {
    (void)argc;
    (void)argv;
    (void)make_app;
    return 0;
}

} // namespace glintfx
