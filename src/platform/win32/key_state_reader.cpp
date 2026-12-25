// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/key_state_reader.hpp"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace glintfx::platform {

namespace {

bool async_is_down(void * /*context*/, int virtual_key) noexcept {
#if defined(_WIN32)
    // The high bit of GetAsyncKeyState is set while the key is down now.
    const auto state = static_cast<unsigned short>(::GetAsyncKeyState(virtual_key));
    return (state & 0x8000U) != 0;
#else
    (void)virtual_key;
    return false;
#endif
}

} // namespace

key_state_reader system_key_state_reader() noexcept {
    return key_state_reader{nullptr, &async_is_down};
}

} // namespace glintfx::platform
