// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>

// platform/wayland/egl_display_use_count.hpp - GL-CTX-SHARED-EGLDISPLAY: how many live users each
// EGLDisplay has. EGL hands the SAME EGLDisplay to every context opened over one wl_display, and
// eglTerminate() ends it for all of them, so only the last user may terminate it.
//
// PURE: no EGL call and no EGL type (the display is an opaque key), so it compiles and is tested on
// both systems.

namespace glintfx::platform {

inline constexpr std::size_t k_egl_display_table_capacity = 16;

enum class egl_display_acquisition : std::uint8_t {
    first_use,  // nobody held this display
    shared_use, // somebody already holds it
    table_full, // a new display and no free slot: nothing was recorded
};

enum class egl_display_release : std::uint8_t {
    last_use,   // the caller has to terminate the display
    still_used, // another user holds it
    unknown,    // never acquired: nothing to terminate
};

class egl_display_use_count {
  public:
    [[nodiscard]] egl_display_acquisition acquire(const void *display) noexcept;
    [[nodiscard]] egl_display_release release(const void *display) noexcept;
};

} // namespace glintfx::platform
