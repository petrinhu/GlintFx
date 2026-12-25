// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <string_view>

#include "platform/error_report_rules.hpp"

// platform/error_report.hpp - APP-MAIN 2 error report: the three system operations the failure
// path needs. One declaration, one definition per backend, chosen by CMake (the same shape as
// platform/system_arguments.hpp):
//   - Windows (platform/win32/error_report.cpp): the console and stderr facts, the stderr write
//     that reaches a console as UTF-16, and the message box.
//   - Linux (platform/wayland/error_report.cpp): the bytes go to descriptor 2 as they came; no
//     box exists there (GODS_LAWS.md GL-07), so the dialog is never asked for.

namespace glintfx::platform {

// Writes `text` (UTF-8) to the stderr channel of the process. Never throws; a failed write leaves
// no other channel to report on, and the exit code still says it.
void write_error_text(std::string_view text) noexcept;

// Reads the facts of the decision. Called before any attach, so the facts describe the process as
// the system gave it. On Linux the values are never used for a decision.
[[nodiscard]] error_report_facts read_error_report_facts() noexcept;

// Shows `text` (UTF-8) in a modal message box. Windows only; Linux does nothing.
void show_error_dialog(std::string_view text) noexcept;

} // namespace glintfx::platform
