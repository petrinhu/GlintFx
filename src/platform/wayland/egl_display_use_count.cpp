// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/egl_display_use_count.hpp"

namespace glintfx::platform {

// STUB for the red step (GODS_LAWS.md GL-20): it compiles and answers wrong on purpose, so the test
// is seen failing before any behaviour exists. Nothing calls it yet.

egl_display_acquisition egl_display_use_count::acquire(const void * /*display*/) noexcept {
    return egl_display_acquisition::table_full;
}

egl_display_release egl_display_use_count::release(const void * /*display*/) noexcept {
    return egl_display_release::unknown;
}

} // namespace glintfx::platform
