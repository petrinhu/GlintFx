// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// platform/win32/key_state_reader.hpp - WIN-INPUT commit 2, atom 2. Asks the
// system whether a virtual key is down RIGHT NOW. The question is injected as a
// function pointer, so the keyboard logic is tested with a fake keyboard and the
// system answer (GetAsyncKeyState) comes only from system_key_state_reader().
namespace glintfx::platform {

struct key_state_reader {
    void *context = nullptr;
    // noexcept: called from the window procedure (GL-22).
    bool (*is_down_fn)(void *context, int virtual_key) noexcept = nullptr;

    // false when no function is set: an unset reader reports every key up.
    [[nodiscard]] bool is_down(int virtual_key) const {
        return is_down_fn != nullptr && is_down_fn(context, virtual_key);
    }
};

// The real reader. Uses GetAsyncKeyState, reading only the high bit (the key is
// down now). GetKeyState is never used: it reports the state as of the last
// message this thread read, which is not "now".
[[nodiscard]] key_state_reader system_key_state_reader() noexcept;

} // namespace glintfx::platform
