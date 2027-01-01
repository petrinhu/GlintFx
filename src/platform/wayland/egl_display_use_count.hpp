// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>

// platform/wayland/egl_display_use_count.hpp - GL-CTX-SHARED-EGLDISPLAY: how many live users each
// EGLDisplay has. EGL hands the SAME EGLDisplay to every context opened over one wl_display, and
// eglTerminate() ends it for all of them, so only the last user may terminate it.
//
// PURE: no EGL call and no EGL type (the display is an opaque key), so it compiles and is tested on
// both systems. Header-only on purpose, like egl_config_attribs.hpp: every fixture line that links
// egl_context_adapter.cpp gets it with no source list to edit.

namespace glintfx::platform {

inline constexpr std::size_t k_egl_display_table_capacity = 16;

enum class egl_display_acquisition : std::uint8_t {
    first_use,  // nobody held this display
    shared_use, // somebody already holds it
    refused,    // nothing was recorded: a new display and no free slot, or no display at all
};

enum class egl_display_release : std::uint8_t {
    last_use,   // the caller has to terminate the display
    still_used, // another user holds it
    unknown,    // never acquired: nothing to terminate
};

// The guard keeps each count and the answer drawn from it in one step, so two users can never both
// be told they were the last one. The eglTerminate() that follows a last_use is the caller's and
// runs outside it: a context is single-thread in v1 (context.hpp), and so is its display.
class egl_display_use_count {
  public:
    [[nodiscard]] egl_display_acquisition acquire(const void *display) noexcept {
        if (display == nullptr) { // what a free slot looks like
            return egl_display_acquisition::refused;
        }
        const std::lock_guard<std::mutex> lock(guard);
        if (slot *held = find(display); held != nullptr) {
            ++held->uses;
            return egl_display_acquisition::shared_use;
        }
        if (slot *free_slot = find(nullptr); free_slot != nullptr) {
            *free_slot = slot{display, 1};
            return egl_display_acquisition::first_use;
        }
        return egl_display_acquisition::refused;
    }

    [[nodiscard]] egl_display_release release(const void *display) noexcept {
        if (display == nullptr) {
            return egl_display_release::unknown;
        }
        const std::lock_guard<std::mutex> lock(guard);
        slot *held = find(display);
        if (held == nullptr) {
            return egl_display_release::unknown;
        }
        if (--held->uses > 0) {
            return egl_display_release::still_used;
        }
        *held = slot{};
        return egl_display_release::last_use;
    }

  private:
    struct slot {
        const void *display = nullptr; // nullptr: free
        std::size_t uses = 0;
    };

    [[nodiscard]] slot *find(const void *display) noexcept {
        for (slot &candidate : slots) {
            if (candidate.display == display) {
                return &candidate;
            }
        }
        return nullptr;
    }

    std::mutex guard;
    std::array<slot, k_egl_display_table_capacity> slots{};
};

// The one table of the process: an EGLDisplay belongs to the process, so its count does too.
[[nodiscard]] inline egl_display_use_count &process_egl_display_uses() noexcept {
    static egl_display_use_count uses;
    return uses;
}

} // namespace glintfx::platform
