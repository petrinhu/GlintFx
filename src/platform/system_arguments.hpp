// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/err.hpp>

#include "core/argument_list.hpp"

// platform/system_arguments.hpp - the arguments the SYSTEM gave this process, for a program whose
// entry passes argv == nullptr. One declaration, one definition per backend, chosen by CMake:
//   - Windows (platform/win32/command_line_argv.cpp): the system command line, as UTF-8.
//   - Linux (platform/wayland/system_arguments.cpp): /proc/self/cmdline, the bytes as they came.
// The program name is not in the list. A failed read is a platform_failure, never an empty list.
// Read at the start of gltfx_run_main: a program that rewrites its own argv before that can change
// what /proc/self/cmdline gives (the setproctitle case).

namespace glintfx::platform {

[[nodiscard]] gltfx_rslt<core::argument_list> system_arguments() noexcept;

} // namespace glintfx::platform
