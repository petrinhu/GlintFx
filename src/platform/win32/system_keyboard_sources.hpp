// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#if defined(_WIN32)

#include "platform/win32/window_keyboard.hpp"

namespace glintfx::platform {

// The keyboard sources of a real window: the asynchronous key state, MapVirtualKeyW, the peek of
// the key messages in the queue, and GetMessageTime. The window input takes them by value.
[[nodiscard]] keyboard_sources system_keyboard_sources() noexcept;

} // namespace glintfx::platform

#endif // defined(_WIN32)
