// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <span>
#include <string_view>

// glintfx/app/command_line.hpp - the arguments the program receives.

namespace glintfx {

// The arguments of the program, in UTF-8 on every system. Each argument is followed in memory by
// a zero byte: data() + size() points at '\0', even for an empty argument and for accented text,
// so it can be passed straight to a C function that expects a zero-terminated string.
// The views are valid while gltfx_run_main() runs; the framework owns the memory.
// Proved by: argument_list_zero_test (the zero after the last byte of every argument: the empty
// one, the accented one, and a megabyte one, on the argv path and on the UTF-16 path).
using gltfx_command_line = std::span<const std::string_view>;

} // namespace glintfx
