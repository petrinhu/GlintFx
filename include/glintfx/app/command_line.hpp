// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <span>
#include <string_view>

// glintfx/app/command_line.hpp - the arguments the program receives.

namespace glintfx {

// The arguments the user typed after the program, in UTF-8 on every system.
//
// The list does not carry the program name: its first element is the first argument typed after
// the program. The path of the executable is not delivered through this list.
//
// Each argument is followed in memory by a zero byte: data() + size() points at '\0', even for an
// empty argument and for accented text, so it can be passed straight to a C function that expects
// a zero-terminated string.
//
// On Linux the bytes arrive exactly as the shell gave them. When the framework reads the system's
// arguments (gltfx_run_main with argv == nullptr), on Windows the system's UTF-16 command line is
// converted to UTF-8; an argument that is not valid UTF-16 is refused, and no list is given at all.
// The rule for Linux and for Windows is the one in run_main.hpp, ARGUMENTS. The Windows side is
// checked only by the CI (see the note on the Windows entry in main.hpp).
//
// On Windows, fopen and std::ifstream with a plain char file name do not open a file whose name has
// accented or non-Latin characters. Build such a path with the wide-character API instead.
//
// The views are valid while gltfx_run_main() runs; the framework owns the memory.
using gltfx_command_line = std::span<const std::string_view>;

} // namespace glintfx
