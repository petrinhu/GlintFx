// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/flush_retry_policy.hpp"

#include <cerrno>

namespace glintfx::platform {

bool flush_errno_lets_read_decide(int errno_value) noexcept { return errno_value == EPIPE; }

bool flush_wait_lets_read_decide(bounded_wait_outcome outcome) noexcept {
    return outcome == bounded_wait_outcome::poll_failed;
}

} // namespace glintfx::platform
