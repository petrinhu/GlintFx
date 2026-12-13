// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <string>
#include <vector>

// platform/win32/command_line_argv.hpp - the Windows half of criterion 10 of the w9 plan: the
// program's arguments, read from the SYSTEM command line (GetCommandLineW + CommandLineToArgvW),
// never from the CRT's __argv, and handed to the library as UTF-8. The UTF-16 to UTF-8 step is
// the pure atom core/utf16_to_utf8; this file only makes the system call and feeds it.
//
// Returns nullopt when the system call fails or when an argument is not valid UTF-16 (a lone
// surrogate). A failure is never papered over with a guessed argument.

namespace glintfx::platform {

[[nodiscard]] std::optional<std::vector<std::string>> command_line_argv_utf8();

} // namespace glintfx::platform
