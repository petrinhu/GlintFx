// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/error_report.hpp"

#include <cstdio>
#include <string_view>

// Linux backend of the error report. The stderr bytes go out as they came. There is no message box
// on Linux (GODS_LAWS.md GL-07): show_error_dialog is empty, and the decision table never calls it
// here (app/app_error_box.hpp, the Linux rows).

namespace glintfx::platform {

void write_error_text(std::string_view text) noexcept {
    // A failed write leaves no other channel to report on, and the exit code still says it.
    static_cast<void>(std::fwrite(text.data(), 1, text.size(), stderr));
}

error_report_facts read_error_report_facts() noexcept {
    // Fixed values: the decision never asks for a box on Linux, so these are never read for one.
    return error_report_facts{console_state::shared, stderr_target::redirected, true};
}

void show_error_dialog(std::string_view) noexcept {}

} // namespace glintfx::platform
