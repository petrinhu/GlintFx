// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/error_report_rules.hpp"

namespace glintfx::platform {

console_state console_from_process_count(std::uint32_t process_count,
                                         bool code_page_nonzero) noexcept {
    if (process_count >= 2U) {
        return console_state::shared;
    }
    if (process_count == 1U) {
        return console_state::alone;
    }
    // No process counted: a console code page means the query failed, not that there is no console.
    return code_page_nonzero ? console_state::shared : console_state::none;
}

stderr_target stderr_from_handle(bool handle_valid, handle_kind kind,
                                 bool console_mode_ok) noexcept {
    if (!handle_valid) {
        return stderr_target::none;
    }
    if (kind == handle_kind::character && console_mode_ok) {
        return stderr_target::console;
    }
    return stderr_target::redirected;
}

} // namespace glintfx::platform
