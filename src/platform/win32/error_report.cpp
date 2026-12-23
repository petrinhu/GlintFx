// SPDX-License-Identifier: AGPL-3.0-or-later

#include "platform/error_report.hpp"

#include <cstdio>
#include <string_view>

// SKELETON (red step): the Windows backend still writes the bytes with fwrite and answers fixed
// facts. The real console and stderr behaviour is the next commit (DC-1, DC-2, DC-4, DC-5).

namespace glintfx::platform {

void write_error_text(std::string_view text) noexcept {
    static_cast<void>(std::fwrite(text.data(), 1, text.size(), stderr));
}

error_report_facts read_error_report_facts() noexcept {
    return error_report_facts{console_state::shared, stderr_target::redirected, true};
}

void show_error_dialog(std::string_view) noexcept {}

} // namespace glintfx::platform
