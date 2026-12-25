// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/cursor_shape.hpp"

#include <cstdint>

// cursor_shape_absent.cpp - the variant CMake compiles when cursor-shape-v1.xml is not on the
// build machine, or when GLINTFX_FORCE_CURSOR_SHAPE_ABSENT is set. It never succeeds, so the
// default cursor falls back to the drawn arrow or to nothing (ordem-wl-entrada.md, rule 10).

namespace glintfx::platform {

bool cursor_shape::open(wayland_display_adapter & /*display*/) noexcept { return false; }

bool cursor_shape::show_default(wl_pointer * /*pointer*/, std::uint32_t /*serial*/) noexcept {
    return false;
}

void cursor_shape::close() noexcept {}

void cursor_shape::forget_pointer() noexcept {}

} // namespace glintfx::platform
