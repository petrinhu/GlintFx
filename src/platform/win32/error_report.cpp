// SPDX-License-Identifier: AGPL-3.0-or-later

#include "platform/error_report.hpp"

#include <cstdio>
#include <string_view>

// RED STUB, throwaway branch, never to be merged. It compiles and does none of the Windows work, so
// that the Windows cases of app_main_error_report_test fail on their assertions.

namespace glintfx::platform {

void write_error_text(std::string_view text) noexcept {
    // The CRT write only: no UTF-16 to a console and no attach to the parent's console.
    static_cast<void>(std::fwrite(text.data(), 1, text.size(), stderr));
}

error_report_facts read_error_report_facts() noexcept {
    // Fixed values, chosen so that no launch shape of the driver expects them.
    return error_report_facts{console_state::alone, stderr_target::none, false};
}

void show_error_dialog(std::string_view) noexcept {}

} // namespace glintfx::platform
