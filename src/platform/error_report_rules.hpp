// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// platform/error_report_rules.hpp - APP-MAIN 2 error report (criteria 9a, 9b and 17): the pure
// classification of the process's console and stderr. No system header here (GODS_LAWS.md GL-19):
// the Windows backend reads the handles and hands the plain facts to these functions, so the rule
// is tested on every system (GODS_LAWS.md GL-04).
//
// The enums live here, the single source; app/app_error_box.hpp re-exports them by
// using-declaration.

namespace glintfx::platform {

// The console state, as the process sees it: `none` when the process has no console, `alone` when
// this process is the only one attached to it, `shared` when another process is too or when the
// query itself failed (the decision then does not ask for a box by guess).
enum class console_state : std::uint8_t { none, alone, shared };

// Where the stderr of the process goes: `console` for a terminal, `redirected` for a file, a pipe,
// the NUL device or anything not known, `none` for an invalid or null handle.
enum class stderr_target : std::uint8_t { console, redirected, none };

// The file type behind the stderr handle, as GetFileType reports it, folded to four values.
enum class handle_kind : std::uint8_t { character, disk, pipe, unknown };

// The facts the Windows backend reads before any decision. desktop_visible is the WSF_VISIBLE flag
// of the current window station (a box in an invisible station would block its caller forever).
struct error_report_facts {
    console_state console;
    stderr_target stderr_where;
    bool desktop_visible;
};

// `process_count` is what GetConsoleProcessList returns; `code_page_nonzero` is GetConsoleCP() !=
// 0. 0 processes with a code page means `none`; 0 processes without one, a failed query, is
// `shared`: the conservative answer.
[[nodiscard]] console_state console_from_process_count(std::uint32_t process_count,
                                                       bool code_page_nonzero) noexcept;

// A character device is a terminal only when the console mode can be read from it. The NUL device
// is also a character device, and it fails the mode query: it counts as `redirected`, so a process
// whose stderr goes to NUL never asks for a box.
[[nodiscard]] stderr_target stderr_from_handle(bool handle_valid, handle_kind kind,
                                               bool console_mode_ok) noexcept;

} // namespace glintfx::platform
