// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/wayland/sigpipe_guard.hpp"

#include <cerrno>
#include <signal.h>

namespace glintfx::platform {

sigpipe_guard::sigpipe_guard() noexcept = default;

sigpipe_guard::~sigpipe_guard() = default;

} // namespace glintfx::platform
