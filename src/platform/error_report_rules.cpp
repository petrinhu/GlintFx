// SPDX-License-Identifier: AGPL-3.0-or-later

#include "platform/error_report_rules.hpp"

// SKELETON (red step of the TDD cycle, GODS_LAWS.md GL-20): the functions answer today's fixed
// values, so every rule that expects another answer fails at run time, not at compile time.

namespace glintfx::platform {

console_state console_from_process_count(std::uint32_t, bool) noexcept {
    return console_state::shared;
}

stderr_target stderr_from_handle(bool, handle_kind, bool) noexcept {
    return stderr_target::redirected;
}

} // namespace glintfx::platform
