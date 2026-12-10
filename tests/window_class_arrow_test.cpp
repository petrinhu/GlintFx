// SPDX-License-Identifier: AGPL-3.0-or-later
#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/win32/display_adapter.hpp"

// Proof level: M. The adapter opens its window class and a message-only window of it, and the
// class must carry the system arrow, so a window of this program never shows a blank pointer.
// The window is message-only and never shown: no focus or pointer of the session moves. Runs in
// CI only (GL-09); here compiled and linked with /WX.
GLINTFX_TEST(the_window_class_has_the_system_arrow) {
    glintfx::platform::win32_display_adapter adapter;
    static_cast<void>(adapter.open());
    GLINTFX_CHECK(adapter.is_open());
    if (!adapter.is_open()) {
        return;
    }
    const auto cursor = reinterpret_cast<HCURSOR>(
        static_cast<std::uintptr_t>(GetClassLongPtrW(adapter.native_handle(), GCLP_HCURSOR)));
    // OCR_NORMAL, the system arrow (IDC_ARROW as a wide resource id: MAKEINTRESOURCEW).
    GLINTFX_CHECK(cursor == LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
}

#endif // defined(_WIN32)
