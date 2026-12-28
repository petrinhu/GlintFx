// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/err.hpp>

#include "core/argument_list.hpp"

// platform/win32/command_line_argv.hpp - the Windows half of criterion 10 of the w9 plan: the
// program's arguments, read from the SYSTEM command line (GetCommandLineW + CommandLineToArgvW),
// never from the CRT's __argv, and handed to the framework as UTF-8. The UTF-16 to UTF-8 step is
// the pure, noexcept seam core/utf16_to_utf8; this file only makes the system calls and feeds it.
//
// noexcept (GL-22, docs/api-conventions.md R3): no exception crosses this function. A failed
// system call gives platform_failure, a lone surrogate in an argument gives invalid_argument, and
// a refused heap gives out_of_memory. A failure is never papered over with a guessed argument.

namespace glintfx::platform {

[[nodiscard]] gltfx_rslt<core::argument_list> command_line_argv_utf8() noexcept;

// The refusal seam (GL-04, mirror of platform/wayland/system_arguments_file.hpp): the same
// conversion over a block already returned by CommandLineToArgvW, so a test can force the refused
// path with a null block. A null block is platform_failure; command_line_argv_utf8() is this
// function fed with the real system call. Internal to the backend: the public surface stays
// platform/system_arguments.hpp.
[[nodiscard]] gltfx_rslt<core::argument_list> command_line_argv_from_block(wchar_t **wide,
                                                                           int count) noexcept;

} // namespace glintfx::platform
